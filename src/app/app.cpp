#include "app.h"

#include "game_app.h"
#include "platform/mtz_input.h"
#include "platform/mtz_audio.h"
#include "platform/mtz_stream.h"
#include "platform/mtz_radio_browser.h"
#include "platform/mtz_video.h"

#include <lvgl.h>

#include <chrono>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>
#include <cstring>
#include <thread>

#if USE_DESKTOP
#include <SDL.h>
#else
#if APP_USE_DRM
#include "src/drivers/display/drm/lv_linux_drm.h"
#else
#include "src/drivers/display/fb/lv_linux_fbdev.h"
#endif
#endif

#ifndef APP_FRAMEBUFFER_DEVICE
#define APP_FRAMEBUFFER_DEVICE "/dev/fb0"
#endif
#ifndef APP_DRM_DEVICE
#define APP_DRM_DEVICE "/dev/dri/card0"
#endif
#ifndef APP_DRM_CONNECTOR_ID
#define APP_DRM_CONNECTOR_ID -1
#endif

namespace mtz {
uint16_t frame[kScreenWidth * kScreenHeight];
}

namespace app {
namespace {

#if USE_DESKTOP
class DesktopFrame {
public:
    bool initialize() {
        if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_TIMER) != 0) {
            std::fprintf(stderr, "Micro Theft: SDL_Init failed: %s\n", SDL_GetError());
            return false;
        }
        window_ = SDL_CreateWindow("Micro Theft",
                                   SDL_WINDOWPOS_CENTERED,
                                   SDL_WINDOWPOS_CENTERED,
                                   mtz::kScreenWidth * 2,
                                   mtz::kScreenHeight * 2,
                                   SDL_WINDOW_ALLOW_HIGHDPI);
        if (!window_) {
            std::fprintf(stderr, "Micro Theft: SDL_CreateWindow failed: %s\n", SDL_GetError());
            return false;
        }
        renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC);
        if (!renderer_) {
            renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_ACCELERATED);
        }
        if (!renderer_) {
            renderer_ = SDL_CreateRenderer(window_, -1, SDL_RENDERER_SOFTWARE);
        }
        if (!renderer_) {
            std::fprintf(stderr, "Micro Theft: SDL_CreateRenderer failed: %s\n", SDL_GetError());
            return false;
        }
        SDL_RenderSetLogicalSize(renderer_, mtz::kScreenWidth, mtz::kScreenHeight);
        texture_ = SDL_CreateTexture(renderer_, SDL_PIXELFORMAT_ARGB8888,
                                     SDL_TEXTUREACCESS_STREAMING,
                                     mtz::kScreenWidth, mtz::kScreenHeight);
        if (!texture_) {
            std::fprintf(stderr, "Micro Theft: SDL_CreateTexture failed: %s\n", SDL_GetError());
            return false;
        }
        SDL_SetTextureBlendMode(texture_, SDL_BLENDMODE_NONE);
        lv_tick_set_cb(SDL_GetTicks);
        lv_delay_set_cb(SDL_Delay);

        display_ = lv_display_create(mtz::kScreenWidth, mtz::kScreenHeight);
        if (!display_) return false;
        framebuffer_.resize(static_cast<size_t>(mtz::kScreenWidth) * mtz::kScreenHeight);
        lv_display_set_driver_data(display_, this);
        lv_display_set_color_format(display_, LV_COLOR_FORMAT_XRGB8888);
        lv_display_set_buffers(display_, framebuffer_.data(), nullptr,
                               framebuffer_.size() * sizeof(framebuffer_[0]),
                               LV_DISPLAY_RENDER_MODE_DIRECT);
        lv_display_set_flush_cb(display_, flush_cb);
        return true;
    }

    ~DesktopFrame() {
        if (display_) {
            lv_display_delete(display_);
            display_ = nullptr;
        }
        if (texture_) SDL_DestroyTexture(texture_);
        if (renderer_) SDL_DestroyRenderer(renderer_);
        if (window_) SDL_DestroyWindow(window_);
        SDL_Quit();
    }

    lv_display_t* display() const { return display_; }

    void shutdown_display() {
        if (display_) {
            lv_display_delete(display_);
            display_ = nullptr;
        }
    }

    bool process_events() {
        SDL_Event event{};
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    return false;
                case SDL_WINDOWEVENT:
                    if (event.window.event == SDL_WINDOWEVENT_CLOSE) return false;
                    break;
                case SDL_KEYDOWN:
                case SDL_KEYUP: {
                    if (mtz_input::textInputActive()) {
                        if (event.type == SDL_KEYDOWN && event.key.repeat == 0) {
                            const SDL_Keycode sym = event.key.keysym.sym;
                            if (sym == SDLK_BACKSPACE) mtz_input::textInputBackspace();
                            else if (sym == SDLK_ESCAPE) mtz_input::textInputCancel();
                            else if (sym == SDLK_RETURN || sym == SDLK_KP_ENTER) mtz_input::textInputSubmit();
                            else if (sym == SDLK_SPACE) mtz_input::textInputAppend(' ');
                            else if (sym >= SDLK_a && sym <= SDLK_z) mtz_input::textInputAppend(static_cast<char>('A' + (sym - SDLK_a)));
                            else if (sym >= SDLK_0 && sym <= SDLK_9) mtz_input::textInputAppend(static_cast<char>('0' + (sym - SDLK_0)));
                            else if (sym == SDLK_MINUS) mtz_input::textInputAppend('-');
                            else if (sym == SDLK_PERIOD) mtz_input::textInputAppend('.');
                            else if (sym == SDLK_COMMA) mtz_input::textInputAppend(',');
                            else if (sym == SDLK_SLASH) mtz_input::textInputAppend('/');
                            else if (sym == SDLK_QUOTE) mtz_input::textInputAppend('\'');
                            else if (sym == SDLK_PLUS) mtz_input::textInputAppend('+');
                            else if (sym == SDLK_EQUALS) mtz_input::textInputAppend('=');
                        }
                        break;
                    }
                    auto action_for = [](SDL_Keycode sym, mtz_input::Action& action) -> bool {
                        switch (sym) {
                            case SDLK_LEFT:
                            case SDLK_a:
                            case SDLK_z:
                                action = mtz_input::Action::Left;
                                return true;
                            case SDLK_RIGHT:
                            case SDLK_d:
                            case SDLK_c:
                                action = mtz_input::Action::Right;
                                return true;
                            case SDLK_UP:
                            case SDLK_w:
                            case SDLK_f:
                                action = mtz_input::Action::Up;
                                return true;
                            case SDLK_DOWN:
                            case SDLK_s:
                            case SDLK_x:
                                action = mtz_input::Action::Down;
                                return true;
                            case SDLK_e:
                                action = mtz_input::Action::Use;
                                return true;
                            case SDLK_LSHIFT:
                            case SDLK_RSHIFT:
                                action = mtz_input::Action::Boost;
                                return true;
                            case SDLK_m:
                                action = mtz_input::Action::Map;
                                return true;
                            case SDLK_LCTRL:
                            case SDLK_RCTRL:
                                action = mtz_input::Action::Shove;
                                return true;
                            case SDLK_r:
                                action = mtz_input::Action::Radio;
                                return true;
                            case SDLK_0:
                                action = mtz_input::Action::Mute;
                                return true;
                            case SDLK_MINUS:
                                action = mtz_input::Action::VolumeDown;
                                return true;
                            case SDLK_EQUALS:
                                action = mtz_input::Action::VolumeUp;
                                return true;
                            case SDLK_t:
                                action = mtz_input::Action::Station;
                                return true;
                            case SDLK_g:
                                action = mtz_input::Action::Siren;
                                return true;
                            case SDLK_p:
                                action = mtz_input::Action::SirenAudio;
                                return true;
                            case SDLK_h:
                                action = mtz_input::Action::Service;
                                return true;
                            case SDLK_RETURN:
                            case SDLK_KP_ENTER:
                            case SDLK_SPACE:
                                action = mtz_input::Action::Press;
                                return true;
                            case SDLK_ESCAPE:
                            case SDLK_BACKSPACE:
                                action = mtz_input::Action::Back;
                                return true;
                            default:
                                return false;
                        }
                    };
                    mtz_input::Action action;
                    if (action_for(event.key.keysym.sym, action)) {
                        if (event.type == SDL_KEYDOWN) mtz_input::post(action, event.key.repeat != 0);
                        else mtz_input::release(action);
                    }
                    break;
                }
                default:
                    break;
            }
        }
        return true;
    }

private:
    static void flush_cb(lv_display_t* display, const lv_area_t* area, uint8_t* px_map) {
        (void)area;
        (void)px_map;
        auto* frame = static_cast<DesktopFrame*>(lv_display_get_driver_data(display));
        if (frame && lv_display_flush_is_last(display)) {
            SDL_UpdateTexture(frame->texture_, nullptr, frame->framebuffer_.data(),
                              mtz::kScreenWidth * static_cast<int>(sizeof(uint32_t)));
            SDL_RenderClear(frame->renderer_);
            SDL_RenderCopy(frame->renderer_, frame->texture_, nullptr, nullptr);
            SDL_RenderPresent(frame->renderer_);
        }
        lv_display_flush_ready(display);
    }

    SDL_Window* window_ = nullptr;
    SDL_Renderer* renderer_ = nullptr;
    SDL_Texture* texture_ = nullptr;
    lv_display_t* display_ = nullptr;
    std::vector<uint32_t> framebuffer_;
};
#else
lv_display_t* init_device_display() {
#if APP_USE_DRM
    auto* display = lv_linux_drm_create();
    if (!display) return nullptr;
    if (lv_linux_drm_set_file(display, APP_DRM_DEVICE, APP_DRM_CONNECTOR_ID) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }
    return display;
#else
    auto* display = lv_linux_fbdev_create();
    if (!display) return nullptr;
    if (lv_linux_fbdev_set_file(display, APP_FRAMEBUFFER_DEVICE) != LV_RESULT_OK) {
        lv_display_delete(display);
        return nullptr;
    }
    return display;
#endif
}
#endif

}  // namespace

namespace {

void write_screenshot(const char* path) {
    if (!path || !path[0]) return;
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) return;
    const int w = mtz::kScreenWidth;
    const int h = mtz::kScreenHeight;
    out << "P6\n" << w << " " << h << "\n255\n";
    for (int i = 0; i < w * h; ++i) {
        const uint16_t p = mtz::frame[i];
        const unsigned char rgb[3] = {
            static_cast<unsigned char>(((p >> 11) & 0x1F) * 255 / 31),
            static_cast<unsigned char>(((p >> 5) & 0x3F) * 255 / 63),
            static_cast<unsigned char>((p & 0x1F) * 255 / 31),
        };
        out.write(reinterpret_cast<const char*>(rgb), 3);
    }
}

struct ScriptEvent {
    long frame;
    int kind;   // 0 action, 1 text, 2 submit, 3 cancel
    mtz_input::Action action;
    std::string text;
};

std::vector<ScriptEvent> parse_script(const char* text) {
    std::vector<ScriptEvent> events;
    if (!text) return events;
    std::string s(text);
    size_t pos = 0;
    while (pos < s.size()) {
        size_t comma = s.find(',', pos);
        std::string item = s.substr(pos, comma == std::string::npos ? std::string::npos : comma - pos);
        auto colon = item.find(':');
        if (colon != std::string::npos) {
            long frame = std::atol(item.substr(0, colon).c_str());
            std::string name = item.substr(colon + 1);
            if (name.rfind("type=", 0) == 0) events.push_back({frame, 1, mtz_input::Action::Press, name.substr(5)});
            else if (name == "textenter") events.push_back({frame, 2, mtz_input::Action::Press, std::string()});
            else if (name == "textesc") events.push_back({frame, 3, mtz_input::Action::Press, std::string()});
            else if (name == "left") events.push_back({frame, 0, mtz_input::Action::Left, std::string()});
            else if (name == "right") events.push_back({frame, 0, mtz_input::Action::Right, std::string()});
            else if (name == "up") events.push_back({frame, 0, mtz_input::Action::Up, std::string()});
            else if (name == "down") events.push_back({frame, 0, mtz_input::Action::Down, std::string()});
            else if (name == "use") events.push_back({frame, 0, mtz_input::Action::Use, std::string()});
            else if (name == "boost") events.push_back({frame, 0, mtz_input::Action::Boost, std::string()});
            else if (name == "map") events.push_back({frame, 0, mtz_input::Action::Map, std::string()});
            else if (name == "shove") events.push_back({frame, 0, mtz_input::Action::Shove, std::string()});
            else if (name == "radio") events.push_back({frame, 0, mtz_input::Action::Radio, std::string()});
            else if (name == "mute") events.push_back({frame, 0, mtz_input::Action::Mute, std::string()});
            else if (name == "voldown") events.push_back({frame, 0, mtz_input::Action::VolumeDown, std::string()});
            else if (name == "volup") events.push_back({frame, 0, mtz_input::Action::VolumeUp, std::string()});
            else if (name == "station") events.push_back({frame, 0, mtz_input::Action::Station, std::string()});
            else if (name == "siren") events.push_back({frame, 0, mtz_input::Action::Siren, std::string()});
            else if (name == "sirenaudio") events.push_back({frame, 0, mtz_input::Action::SirenAudio, std::string()});
            else if (name == "service") events.push_back({frame, 0, mtz_input::Action::Service, std::string()});
            else if (name == "press") events.push_back({frame, 0, mtz_input::Action::Press, std::string()});
            else if (name == "back") events.push_back({frame, 0, mtz_input::Action::Back, std::string()});
        }
        if (comma == std::string::npos) break;
        pos = comma + 1;
    }
    return events;
}

}  // namespace

int Application::run() {
    lv_init();

#if USE_DESKTOP
    DesktopFrame desktop;
    if (!desktop.initialize()) return 1;
    lv_display_t* display = desktop.display();
#else
    lv_display_t* display = init_device_display();
    if (!display) {
        std::fprintf(stderr, "Micro Theft: failed to initialize display\n");
        return 1;
    }
    mtz_input::init();
#endif
    if (!display) return 1;

    lv_obj_t* canvas = lv_canvas_create(lv_screen_active());
    lv_obj_remove_style_all(canvas);
    lv_obj_set_pos(canvas, 0, 0);
    lv_obj_set_size(canvas, mtz::kScreenWidth, mtz::kScreenHeight);
    lv_canvas_set_buffer(canvas, mtz::frame, mtz::kScreenWidth, mtz::kScreenHeight,
                         LV_COLOR_FORMAT_RGB565);

    game_setup();

    const char* shot_path = std::getenv("MTZ_SCREENSHOT");
    const long shot_frame = std::getenv("MTZ_SCREENSHOT_FRAME") ? std::atol(std::getenv("MTZ_SCREENSHOT_FRAME")) : 60;
    const long max_frames = std::getenv("MTZ_FRAMES") ? std::atol(std::getenv("MTZ_FRAMES")) : -1;
    const auto script = parse_script(std::getenv("MTZ_INPUT_SCRIPT"));
    size_t script_index = 0;
    long frame_number = 0;
    bool running = true;
    auto next_frame = std::chrono::steady_clock::now();
    while (running && !game_should_quit()) {
#if USE_DESKTOP
        running = desktop.process_events();
#else
        mtz_input::poll();
#endif
        if (!running) break;
        while (script_index < script.size() && script[script_index].frame <= frame_number) {
            const auto &ev = script[script_index];
            if (ev.kind == 1) {
                for (char c : ev.text) mtz_input::textInputAppend(c);
            } else if (ev.kind == 2) {
                mtz_input::textInputSubmit();
            } else if (ev.kind == 3) {
                mtz_input::textInputCancel();
            } else {
                const auto action = ev.action;
                mtz_input::post(action);
                if (action == mtz_input::Action::Left || action == mtz_input::Action::Right ||
                    action == mtz_input::Action::Up || action == mtz_input::Action::Down) {
                    mtz_input::release(action);
                }
            }
            ++script_index;
        }
        game_loop();
        lv_obj_invalidate(canvas);
        lv_timer_handler();
        const int target_fps = game_target_fps();
        if (shot_path && frame_number == shot_frame) {
            write_screenshot(shot_path);
        }
        ++frame_number;
        if (max_frames >= 0 && frame_number >= max_frames) break;
        if (shot_path && frame_number > shot_frame) break;

        next_frame += std::chrono::milliseconds(target_fps == 30 ? 33 : 16);
        const auto now = std::chrono::steady_clock::now();
        if (now < next_frame) {
            std::this_thread::sleep_until(next_frame);
        } else if (now > next_frame + std::chrono::milliseconds(100)) {
            next_frame = now;
        }
    }

    mtz_radio_browser::shutdown();
    mtz_stream::stop();
    mtz_audio::shutdown();

#if USE_DESKTOP
    desktop.shutdown_display();
    lv_deinit();
#else
    mtz_input::shutdown();
    lv_display_delete(display);
    lv_deinit();
#endif
    return 0;
}

}  // namespace app
