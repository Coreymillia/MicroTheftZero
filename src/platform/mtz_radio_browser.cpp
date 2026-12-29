#include "mtz_radio_browser.h"

#include <nlohmann/json.hpp>

#include <curl/curl.h>

#include <algorithm>
#include <atomic>
#include <cctype>
#include <mutex>
#include <string>
#include <thread>
#include <unordered_set>
#include <vector>

namespace mtz_radio_browser {
namespace {

using Json = nlohmann::json;

const char *const kUserAgent = "MicroTheft/0.2.3";
const char *const kMirrors[3] = {
  "https://de1.api.radio-browser.info",
  "https://de2.api.radio-browser.info",
  "https://all.api.radio-browser.info",
};
const long kConnectTimeoutMs = 5000L;
const long kRequestTimeoutMs = 12000L;
const size_t kMaxResponseBytes = 1024 * 1024;

struct CurlGlobal {
  CurlGlobal() { curl_global_init(CURL_GLOBAL_DEFAULT); }
  ~CurlGlobal() { curl_global_cleanup(); }
};
void ensureCurl() {
  static CurlGlobal global;
  (void)global;
}

struct CurlHandle {
  CURL *handle = curl_easy_init();
  ~CurlHandle() {
    if (handle) curl_easy_cleanup(handle);
  }
};

std::string trim(const std::string &value) {
  size_t start = 0;
  while (start < value.size() && std::isspace(static_cast<unsigned char>(value[start]))) ++start;
  size_t end = value.size();
  while (end > start && std::isspace(static_cast<unsigned char>(value[end - 1]))) --end;
  return value.substr(start, end - start);
}

std::string urlEncode(const std::string &value) {
  static const char *HEX = "0123456789ABCDEF";
  std::string out;
  out.reserve(value.size() * 3);
  for (unsigned char ch : value) {
    const bool plain = (ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') ||
                       (ch >= '0' && ch <= '9') || ch == '-' || ch == '_' || ch == '.' || ch == '~';
    if (plain) out.push_back(static_cast<char>(ch));
    else {
      out.push_back('%');
      out.push_back(HEX[(ch >> 4) & 15]);
      out.push_back(HEX[ch & 15]);
    }
  }
  return out;
}

std::string buildUrl(const std::string &mirror, const std::string &query) {
  std::string url = mirror + "/json/stations/search?hidebroken=true&order=clickcount&reverse=true&limit=" + std::to_string(MAX_RESULTS);
  if (!query.empty()) url += "&name=" + urlEncode(query);
  return url;
}

struct Response {
  std::string body;
  bool tooLarge = false;
};

size_t writeCallback(char *ptr, size_t size, size_t count, void *userdata) {
  auto *resp = static_cast<Response *>(userdata);
  const size_t total = size * count;
  if (!resp) return 0;
  if (total > kMaxResponseBytes || resp->body.size() > kMaxResponseBytes - total) {
    resp->tooLarge = true;
    return 0;
  }
  resp->body.append(ptr, total);
  return total;
}

int progressCallback(void *userdata, curl_off_t, curl_off_t, curl_off_t, curl_off_t) {
  const auto *cancel = static_cast<const std::atomic<bool> *>(userdata);
  return (cancel && cancel->load(std::memory_order_relaxed)) ? 1 : 0;
}

bool fetchUrl(const std::string &url, const std::atomic<bool> *cancel, std::string &body,
              std::string &error, bool &cancelled) {
  ensureCurl();
  CurlHandle curl;
  if (!curl.handle) {
    error = "HTTP CLIENT UNAVAILABLE";
    return false;
  }
  Response resp;
  curl_easy_setopt(curl.handle, CURLOPT_URL, url.c_str());
  curl_easy_setopt(curl.handle, CURLOPT_USERAGENT, kUserAgent);
  curl_easy_setopt(curl.handle, CURLOPT_FOLLOWLOCATION, 1L);
  curl_easy_setopt(curl.handle, CURLOPT_MAXREDIRS, 3L);
  curl_easy_setopt(curl.handle, CURLOPT_CONNECTTIMEOUT_MS, kConnectTimeoutMs);
  curl_easy_setopt(curl.handle, CURLOPT_TIMEOUT_MS, kRequestTimeoutMs);
  curl_easy_setopt(curl.handle, CURLOPT_NOSIGNAL, 1L);
  curl_easy_setopt(curl.handle, CURLOPT_FAILONERROR, 1L);
  curl_easy_setopt(curl.handle, CURLOPT_ACCEPT_ENCODING, "");
  curl_easy_setopt(curl.handle, CURLOPT_WRITEFUNCTION, writeCallback);
  curl_easy_setopt(curl.handle, CURLOPT_WRITEDATA, &resp);
  curl_easy_setopt(curl.handle, CURLOPT_NOPROGRESS, 0L);
  curl_easy_setopt(curl.handle, CURLOPT_XFERINFOFUNCTION, progressCallback);
  curl_easy_setopt(curl.handle, CURLOPT_XFERINFODATA, cancel);
  const CURLcode code = curl_easy_perform(curl.handle);
  if (cancel && cancel->load(std::memory_order_relaxed)) {
    cancelled = true;
    return false;
  }
  if (resp.tooLarge) {
    error = "TOO MANY RESULTS";
    return false;
  }
  if (code != CURLE_OK) {
    error = code == CURLE_OPERATION_TIMEDOUT ? "SEARCH TIMED OUT" : "NETWORK ERROR";
    return false;
  }
  body = std::move(resp.body);
  return true;
}

void parseStations(const std::string &body, SearchResult &out) {
  Json doc = Json::parse(body, nullptr, false);
  if (doc.is_discarded() || !doc.is_array()) {
    radio::copyText(out.error, sizeof out.error, "INVALID RESPONSE");
    return;
  }
  std::unordered_set<std::string> seen;
  for (const Json &item : doc) {
    if (out.count >= MAX_RESULTS) break;
    if (!item.is_object()) continue;
    const std::string id = trim(item.value("stationuuid", std::string()));
    const std::string rawName = trim(item.value("name", std::string()));
    std::string url = trim(item.value("url_resolved", std::string()));
    if (url.empty()) url = trim(item.value("url", std::string()));
    if (rawName.empty() || url.empty()) continue;
    if (url.rfind("http://", 0) != 0 && url.rfind("https://", 0) != 0) continue;
    const std::string key = id.empty() ? url : id;
    if (!seen.insert(key).second) continue;
    radio::Station &s = out.items[out.count];
    memset(&s, 0, sizeof s);
    radio::sanitizeDisplay(rawName.c_str(), s.name, sizeof s.name);
    radio::copyText(s.url, sizeof s.url, url.c_str());
    radio::copyText(s.codec, sizeof s.codec, trim(item.value("codec", std::string())).c_str());
    radio::copyText(s.country, sizeof s.country, trim(item.value("countrycode", std::string())).c_str());
    int bitrate = 0;
    if (item.contains("bitrate") && item["bitrate"].is_number()) {
      const double value = item["bitrate"].get<double>();
      if (value > 0 && value < 100000) bitrate = static_cast<int>(value);
    }
    s.bitrate = static_cast<int16_t>(bitrate > 32767 ? 32767 : bitrate);
    out.count++;
  }
  if (out.count == 0) radio::copyText(out.error, sizeof out.error, "NO STATIONS FOUND");
  out.success = true;
}

SearchResult runSearch(const std::string &query, const std::atomic<bool> *cancel) {
  SearchResult result;
  for (int i = 0; i < 3; i++) {
    if (cancel && cancel->load(std::memory_order_relaxed)) {
      result.cancelled = true;
      radio::copyText(result.error, sizeof result.error, "SEARCH CANCELLED");
      return result;
    }
    std::string body, error;
    bool cancelled = false;
    if (!fetchUrl(buildUrl(kMirrors[i], query), cancel, body, error, cancelled)) {
      if (cancelled) {
        result.cancelled = true;
        radio::copyText(result.error, sizeof result.error, "SEARCH CANCELLED");
        return result;
      }
      radio::copyText(result.error, sizeof result.error, error.c_str());
      continue;
    }
    parseStations(body, result);
    if (result.success) return result;
    if (result.error[0] == 0) radio::copyText(result.error, sizeof result.error, "INVALID RESPONSE");
  }
  if (result.error[0] == 0) radio::copyText(result.error, sizeof result.error, "RADIO BROWSER UNAVAILABLE");
  return result;
}

std::mutex resultMutex;
std::thread worker;
std::atomic<bool> cancelRequested{false};
std::atomic<bool> running{false};
bool hasPending = false;
SearchResult pending;

void joinWorker() {
  if (worker.joinable()) worker.join();
}

}  // namespace

void startSearch(const char *query) {
  cancel();
  joinWorker();
  {
    std::lock_guard<std::mutex> lock(resultMutex);
    hasPending = false;
  }
  const std::string q = query ? trim(query) : "";
  cancelRequested.store(false);
  running.store(true);
  worker = std::thread([q]() {
    SearchResult result = runSearch(q, &cancelRequested);
    {
      std::lock_guard<std::mutex> lock(resultMutex);
      pending = result;
      hasPending = true;
    }
    running.store(false);
  });
}

bool takeResult(SearchResult &out) {
  bool ready = false;
  {
    std::lock_guard<std::mutex> lock(resultMutex);
    if (hasPending) {
      out = pending;
      hasPending = false;
      ready = true;
    }
  }
  if (ready) joinWorker();
  return ready;
}

bool inProgress() { return running.load(); }

void cancel() { cancelRequested.store(true); }

void shutdown() {
  cancel();
  joinWorker();
}

}  // namespace mtz_radio_browser
