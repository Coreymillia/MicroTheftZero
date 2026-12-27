#include "mtz_audio.h"

#include <algorithm>
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <mutex>
#include <thread>
#include <vector>

#if USE_DESKTOP
#include <SDL.h>
#else
#include <dlfcn.h>
#endif

namespace mtz_audio {
namespace {

constexpr int kRate = 22050;
constexpr int kChannels = 2;
constexpr int kBlock = 256;
constexpr int kVoices = 8;
constexpr float kRadioGain = 0.32f;
constexpr float kSirenGain = 0.28f;

using Buf = std::vector<int16_t>;

void addTo(Buf &b, int i, float v) {
    if (i < 0 || i >= static_cast<int>(b.size())) return;
    int x = static_cast<int>(b[static_cast<size_t>(i)]) + static_cast<int>(v * 32767.0f);
    if (x > 32767) x = 32767;
    if (x < -32768) x = -32768;
    b[static_cast<size_t>(i)] = static_cast<int16_t>(x);
}

void addTone(Buf &b, float start, float dur, float f0, float f1, float gain, int wave) {
    const int off = static_cast<int>(start * kRate);
    const int n = static_cast<int>(dur * kRate);
    if (static_cast<int>(b.size()) < off + n) b.resize(static_cast<size_t>(off + n), 0);
    double phase = 0.0;
    for (int i = 0; i < n; i++) {
        const float t = n > 0 ? static_cast<float>(i) / static_cast<float>(n) : 0.0f;
        const float f = f0 + (f1 - f0) * t;
        phase += f / kRate;
        const float p = static_cast<float>(phase - std::floor(phase));
        float s;
        if (wave == 0) s = p < 0.5f ? 1.0f : -1.0f;
        else if (wave == 1) s = 2.0f * p - 1.0f;
        else s = std::sin(static_cast<float>(phase * 6.2831853));
        const float attack = std::min(1.0f, static_cast<float>(i) / (0.006f * kRate));
        const float env = attack * (1.0f - t * 0.85f);
        addTo(b, off + i, s * env * gain);
    }
}

void addNoise(Buf &b, float start, float dur, float gain, uint32_t seed, bool decay = true) {
    const int off = static_cast<int>(start * kRate);
    const int n = static_cast<int>(dur * kRate);
    if (static_cast<int>(b.size()) < off + n) b.resize(static_cast<size_t>(off + n), 0);
    uint32_t s = seed ? seed : 1;
    for (int i = 0; i < n; i++) {
        s ^= s << 13;
        s ^= s >> 17;
        s ^= s << 5;
        const float t = n > 0 ? static_cast<float>(i) / static_cast<float>(n) : 0.0f;
        const float nz = static_cast<float>(static_cast<int32_t>(s)) / 2147483648.0f;
        addTo(b, off + i, nz * gain * (decay ? (1.0f - t) * (1.0f - t) : 1.0f));
    }
}

void buildSfx(Buf &out, Sfx id) {
    switch (id) {
        case Sfx::COIN:
            addTone(out, 0.0f, 0.055f, 880.0f, 880.0f, 0.32f, 0);
            addTone(out, 0.055f, 0.12f, 1318.0f, 1318.0f, 0.32f, 0);
            break;
        case Sfx::CRASH:
            addNoise(out, 0.0f, 0.28f, 0.42f, 0x1234567u);
            addTone(out, 0.0f, 0.18f, 95.0f, 55.0f, 0.35f, 1);
            break;
        case Sfx::BOOST:
            addTone(out, 0.0f, 0.45f, 210.0f, 980.0f, 0.24f, 1);
            addNoise(out, 0.0f, 0.45f, 0.10f, 0x91a2b3cu, false);
            break;
        case Sfx::DOOR:
            addTone(out, 0.0f, 0.10f, 150.0f, 85.0f, 0.30f, 0);
            addNoise(out, 0.0f, 0.05f, 0.16f, 0x3333333u);
            break;
        case Sfx::STEP:
            addNoise(out, 0.0f, 0.035f, 0.16f, 0x5555555u);
            break;
        case Sfx::SHOVE:
            addNoise(out, 0.0f, 0.12f, 0.34f, 0x7777777u);
            addTone(out, 0.0f, 0.10f, 180.0f, 110.0f, 0.22f, 1);
            break;
        case Sfx::HIT:
            addNoise(out, 0.0f, 0.30f, 0.48f, 0xabcdef1u);
            addTone(out, 0.0f, 0.22f, 75.0f, 45.0f, 0.40f, 1);
            break;
        case Sfx::TALK:
            addTone(out, 0.0f, 0.045f, 660.0f, 660.0f, 0.20f, 2);
            addTone(out, 0.055f, 0.045f, 760.0f, 760.0f, 0.18f, 2);
            break;
        case Sfx::PAINT:
            addTone(out, 0.0f, 0.07f, 523.25f, 523.25f, 0.22f, 2);
            addTone(out, 0.07f, 0.07f, 659.25f, 659.25f, 0.22f, 2);
            addTone(out, 0.14f, 0.10f, 783.99f, 783.99f, 0.22f, 2);
            break;
        case Sfx::SELECT:
            addTone(out, 0.0f, 0.04f, 720.0f, 720.0f, 0.16f, 0);
            break;
        case Sfx::STAR_UP:
            addTone(out, 0.0f, 0.085f, 740.0f, 988.0f, 0.19f, 2);
            addTone(out, 0.085f, 0.11f, 988.0f, 740.0f, 0.19f, 2);
            break;
        case Sfx::STAR_DOWN:
            addTone(out, 0.0f, 0.09f, 660.0f, 660.0f, 0.15f, 2);
            addTone(out, 0.09f, 0.15f, 440.0f, 392.0f, 0.15f, 2);
            break;
        case Sfx::SNIPE:
            addTone(out, 0.0f, 0.055f, 1175.0f, 1568.0f, 0.20f, 2);
            addTone(out, 0.065f, 0.06f, 1568.0f, 1319.0f, 0.20f, 2);
            addTone(out, 0.135f, 0.12f, 1760.0f, 1760.0f, 0.17f, 2);
            break;
        case Sfx::REPAIR:
            addTone(out, 0.0f, 0.06f, 520.0f, 780.0f, 0.20f, 0);
            addTone(out, 0.075f, 0.10f, 780.0f, 1040.0f, 0.20f, 2);
            addNoise(out, 0.035f, 0.04f, 0.12f, 0x2468aceu);
            break;
        default:
            break;
    }
}

Buf buildRadioChill() {
    const int noteLen = kRate / 4;   // 0.25 s, eighth notes at 120 BPM
    const int notesPerBar = 8, bars = 4;
    Buf b(static_cast<size_t>(noteLen * notesPerBar * bars), 0);
    static const float CHORDS[4][4] = {
        {130.81f, 164.81f, 196.00f, 261.63f},
        {110.00f, 130.81f, 164.81f, 220.00f},
        {87.31f, 110.00f, 130.81f, 174.61f},
        {98.00f, 123.47f, 146.83f, 196.00f},
    };
    static const int SEQ[8] = {0, 1, 2, 1, 3, 2, 1, 2};
    for (int bar = 0; bar < bars; bar++) {
        const float *chord = CHORDS[bar];
        for (int n = 0; n < notesPerBar; n++) {
            const int off = (bar * notesPerBar + n) * noteLen;
            const float arp = chord[SEQ[n]] * 2.0f;
            const float bass = chord[0];
            double ap = 0.0, bp = 0.0;
            uint32_t noise = static_cast<uint32_t>(bar * 31 + n * 17 + 3);
            for (int i = 0; i < noteLen; i++) {
                const float t = static_cast<float>(i) / static_cast<float>(noteLen);
                const float env = std::min(1.0f, i / (0.004f * kRate)) * (1.0f - t * 0.75f);
                ap += arp / kRate;
                bp += bass / kRate;
                const float a = (ap - std::floor(ap)) < 0.5 ? 1.0f : -1.0f;
                const float bs = (bp - std::floor(bp)) < 0.5 ? 1.0f : -1.0f;
                float v = a * env * 0.13f + bs * (n % 2 == 0 ? 0.18f : 0.10f) * (1.0f - t * 0.5f);
                if (n % 2 == 0) {
                    noise ^= noise << 13;
                    noise ^= noise >> 17;
                    noise ^= noise << 5;
                    const float nz = static_cast<float>(static_cast<int32_t>(noise)) / 2147483648.0f;
                    v += nz * (i < 300 ? (1.0f - i / 300.0f) : 0.0f) * 0.07f;
                }
                addTo(b, off + i, v);
            }
        }
    }
    return b;
}

// Faster, brighter 150 BPM tune for the radio's second track.
Buf buildRadioUpbeat() {
    const int noteLen = kRate / 5;   // 0.20 s, eighth notes at 150 BPM
    const int notesPerBar = 8, bars = 4;
    Buf b(static_cast<size_t>(noteLen * notesPerBar * bars), 0);
    static const float CHORDS[4][4] = {
        {130.81f, 164.81f, 196.00f, 261.63f},
        {174.61f, 220.00f, 261.63f, 349.23f},
        {196.00f, 246.94f, 293.66f, 392.00f},
        {130.81f, 164.81f, 196.00f, 261.63f},
    };
    static const int SEQ[8] = {0, 2, 1, 3, 2, 3, 1, 2};
    for (int bar = 0; bar < bars; bar++) {
        const float *chord = CHORDS[bar];
        for (int n = 0; n < notesPerBar; n++) {
            const int off = (bar * notesPerBar + n) * noteLen;
            const float arp = chord[SEQ[n]] * 4.0f;
            const float bass = chord[0];
            double ap = 0.0, bp = 0.0;
            uint32_t noise = static_cast<uint32_t>(bar * 53 + n * 29 + 7);
            for (int i = 0; i < noteLen; i++) {
                const float t = static_cast<float>(i) / static_cast<float>(noteLen);
                const float env = std::min(1.0f, i / (0.003f * kRate)) * (1.0f - t * 0.55f);
                ap += arp / kRate;
                bp += bass / kRate;
                const float a = (ap - std::floor(ap)) < 0.5 ? 1.0f : -0.6f;
                const float bs = (bp - std::floor(bp)) < 0.5 ? 1.0f : -1.0f;
                float v = a * env * 0.17f + bs * (n % 4 == 0 ? 0.22f : 0.13f) * (1.0f - t * 0.35f);
                if (n % 2 == 0) {
                    noise ^= noise << 13;
                    noise ^= noise >> 17;
                    noise ^= noise << 5;
                    const float nz = static_cast<float>(static_cast<int32_t>(noise)) / 2147483648.0f;
                    v += nz * (i < 220 ? (1.0f - i / 220.0f) : 0.0f) * 0.09f;
                }
                addTo(b, off + i, v);
            }
        }
    }
    return b;
}

Buf buildSiren() {
    Buf b(static_cast<size_t>(kRate * 2), 0);
    double phase = 0.0;
    for (int i = 0; i < kRate * 2; i++) {
        const float t = static_cast<float>(i) / kRate;
        const float f = 700.0f + 200.0f * std::sin(3.14159265f * t);
        phase += f / kRate;
        const float s = std::sin(static_cast<float>(phase * 6.2831853));
        addTo(b, i, s * kSirenGain);
    }
    return b;
}

struct Voice {
    int sfx = -1;
    size_t pos = 0;
};

Buf soundBufs[static_cast<int>(Sfx::COUNT)];
Buf radioBufs[2], sirenBuf;
Voice voices[kVoices];
int nextVoice = 0;
int radioTrack = 0;
size_t radioPos = 0, sirenPos = 0;

std::mutex voiceMutex;
std::atomic<bool> soundOn{true};
std::atomic<bool> radioOn{true};
std::atomic<bool> radioActive{false};
std::atomic<bool> sirenActive{false};
std::atomic<int> volumePercent{70};
std::atomic<bool> mutedFlag{false};
std::atomic<bool> quitting{false};
std::thread worker;
bool initialized = false;
bool available = false;

#if USE_DESKTOP
SDL_AudioDeviceID sdlDevice = 0;
#else
void *alsaHandle = nullptr;
void *pcm = nullptr;
using PcmOpen = int (*)(void **, const char *, int, int);
using PcmSetParams = int (*)(void *, int, int, unsigned int, unsigned int, int, unsigned int);
using PcmWrite = long (*)(void *, const void *, unsigned long);
using PcmRecover = int (*)(void *, int, int);
using PcmClose = int (*)(void *);
PcmOpen fnOpen = nullptr;
PcmSetParams fnSetParams = nullptr;
PcmWrite fnWrite = nullptr;
PcmRecover fnRecover = nullptr;
PcmClose fnClose = nullptr;
#endif

void mixBlock(int16_t *out) {
    static float mono[kBlock];
    for (int i = 0; i < kBlock; i++) mono[i] = 0.0f;
    if (soundOn.load()) {
        std::lock_guard<std::mutex> lock(voiceMutex);
        for (auto &v : voices) {
            if (v.sfx < 0) continue;
            const Buf &b = soundBufs[v.sfx];
            if (v.pos >= b.size()) {
                v.sfx = -1;
                continue;
            }
            for (int i = 0; i < kBlock && v.pos < b.size(); i++, v.pos++)
                mono[i] += static_cast<float>(b[v.pos]) / 32768.0f;
            if (v.pos >= b.size()) v.sfx = -1;
        }
    }
    if (radioOn.load() && radioActive.load()) {
        for (int i = 0; i < kBlock; i++) {
            Buf &rb = radioBufs[radioTrack];
            if (radioPos >= rb.size()) {
                radioTrack ^= 1;
                radioPos = 0;
                continue;
            }
            mono[i] += (static_cast<float>(rb[radioPos]) / 32768.0f) * kRadioGain;
            radioPos++;
        }
    }
    if (sirenActive.load() && !sirenBuf.empty()) {
        for (int i = 0; i < kBlock; i++) {
            mono[i] += (static_cast<float>(sirenBuf[sirenPos]) / 32768.0f);
            if (++sirenPos >= sirenBuf.size()) sirenPos = 0;
        }
    }
    const float master = mutedFlag.load() ? 0.0f : static_cast<float>(volumePercent.load()) / 100.0f;
    for (int i = 0; i < kBlock; i++) {
        float v = mono[i] * master;
        if (v > 1.0f) v = 1.0f;
        if (v < -1.0f) v = -1.0f;
        const int16_t s = static_cast<int16_t>(v * 32767.0f);
        out[i * 2] = s;
        out[i * 2 + 1] = s;
    }
}

#if USE_DESKTOP
bool openBackend() {
    if (SDL_InitSubSystem(SDL_INIT_AUDIO) != 0) return false;
    SDL_AudioSpec want{};
    want.freq = kRate;
    want.format = AUDIO_S16SYS;
    want.channels = kChannels;
    want.samples = 512;
    sdlDevice = SDL_OpenAudioDevice(nullptr, 0, &want, nullptr, 0);
    if (!sdlDevice) return false;
    SDL_PauseAudioDevice(sdlDevice, 0);
    return true;
}
void closeBackend() {
    if (sdlDevice) {
        SDL_PauseAudioDevice(sdlDevice, 1);
        SDL_ClearQueuedAudio(sdlDevice);
        SDL_CloseAudioDevice(sdlDevice);
        sdlDevice = 0;
    }
}
void workerLoop() {
    int16_t out[kBlock * 2];
    while (!quitting.load()) {
        mixBlock(out);
        const Uint32 cap = static_cast<Uint32>(kBlock * kChannels * sizeof(int16_t) * 4);
        if (SDL_GetQueuedAudioSize(sdlDevice) < cap) SDL_QueueAudio(sdlDevice, out, sizeof out);
        std::this_thread::sleep_for(std::chrono::milliseconds(11));
    }
}
#else
bool openBackend() {
    alsaHandle = dlopen("libasound.so.2", RTLD_NOW);
    if (!alsaHandle) return false;
    fnOpen = reinterpret_cast<PcmOpen>(dlsym(alsaHandle, "snd_pcm_open"));
    fnSetParams = reinterpret_cast<PcmSetParams>(dlsym(alsaHandle, "snd_pcm_set_params"));
    fnWrite = reinterpret_cast<PcmWrite>(dlsym(alsaHandle, "snd_pcm_writei"));
    fnRecover = reinterpret_cast<PcmRecover>(dlsym(alsaHandle, "snd_pcm_recover"));
    fnClose = reinterpret_cast<PcmClose>(dlsym(alsaHandle, "snd_pcm_close"));
    if (!fnOpen || !fnSetParams || !fnWrite || !fnRecover || !fnClose) return false;
    static const char *devices[] = {
        "default",
        "sysdefault",
        "plughw:CARD=ES8389Audio,DEV=0",
        "plughw:1,0",
        "hw:1,0",
    };
    for (const char *dev : devices) {
        void *handle = nullptr;
        if (fnOpen(&handle, dev, 0, 0) != 0) continue;
        // S16_LE = 2, RW_INTERLEAVED = 3, soft resample on, 60 ms latency.
        if (fnSetParams(handle, 2, 3, kChannels, kRate, 1, 60000) == 0) {
            pcm = handle;
            return true;
        }
        fnClose(handle);
    }
    return false;
}
void closeBackend() {
    if (pcm && fnClose) fnClose(pcm);
    pcm = nullptr;
    if (alsaHandle) dlclose(alsaHandle);
    alsaHandle = nullptr;
}
void workerLoop() {
    int16_t out[kBlock * 2];
    while (!quitting.load()) {
        mixBlock(out);
        if (!pcm) break;
        const long w = fnWrite(pcm, out, kBlock);
        if (w < 0) fnRecover(pcm, static_cast<int>(w), 1);
    }
}
#endif

void buildBuffers() {
    for (int i = 0; i < static_cast<int>(Sfx::COUNT); i++)
        buildSfx(soundBufs[i], static_cast<Sfx>(i));
    radioBufs[0] = buildRadioChill();
    radioBufs[1] = buildRadioUpbeat();
    sirenBuf = buildSiren();
}

}  // namespace

void init() {
    if (initialized) return;
    initialized = true;
    buildBuffers();
    if (!openBackend()) {
        available = false;
        return;
    }
    available = true;
    quitting.store(false);
    worker = std::thread(workerLoop);
}

void shutdown() {
    if (!initialized) return;
    quitting.store(true);
    if (worker.joinable()) worker.join();
    closeBackend();
    available = false;
    initialized = false;
}

void play(Sfx sfx) {
    if (!available || !soundOn.load()) return;
    const int index = static_cast<int>(sfx);
    if (index < 0 || index >= static_cast<int>(Sfx::COUNT)) return;
    if (soundBufs[index].empty()) return;
    std::lock_guard<std::mutex> lock(voiceMutex);
    Voice &v = voices[nextVoice];
    nextVoice = (nextVoice + 1) % kVoices;
    v.sfx = index;
    v.pos = 0;
}

void set_sound(bool on) {
    soundOn.store(on);
    if (!on) {
        std::lock_guard<std::mutex> lock(voiceMutex);
        for (auto &v : voices) v.sfx = -1;
    }
}

void set_radio(bool on) { radioOn.store(on); }
void set_radio_active(bool active) { radioActive.store(active); }
void set_siren_active(bool active) { sirenActive.store(active); }

void set_volume(int percent) {
    if (percent < 0) percent = 0;
    if (percent > 100) percent = 100;
    volumePercent.store(percent);
}
int volume() { return volumePercent.load(); }
void set_muted(bool muted) { mutedFlag.store(muted); }
bool muted() { return mutedFlag.load(); }

}  // namespace mtz_audio
