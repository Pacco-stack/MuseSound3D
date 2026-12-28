// MuseSound3DBox — plugin.cpp
// VISE plugin entry points + glue: glmusic:car in, glmusic:beat out.
// Architecture (PLAN.md §2.1):
//   Spotify desktop --WASAPI process loopback--> ring --DSP (glmusic:car)-->
//   WinMM waveOut. The .luau (v3) marks Spotify frames with cmd 9, so this
//   plugin can tell them apart from folder-MP3 frames (cmd 0) — see the
//   design correction in BUILD-STATUS.md. No game hooks, no station clone,
//   no game-memory reads: audio never passes through the cabin radio emitter.
// SPDX-License-Identifier: GPL-3.0-or-later
#define NOMINMAX
#include <vise.hpp>

#include <algorithm>  // std::clamp (plugin.cpp:257) — MSVC C3861 without it
#include <atomic>
#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "beat.h"
#include "capture.h"
#include "common.h"
#include "config.h"
#include "dsp.h"
#include "log.h"
#include "output.h"

namespace {

// --- Unbuffered diagnostic log -------------------------------------------
// WriteFile + FlushFileBuffers straight to disk: survives a __fastfail in
// a way CRT stdio (fputs/fflush) may not if the crash corrupts CRT state.
// The .diag file lives next to the .asi; the workflow uploads it always.
void diag_write(const std::wstring& dir, const char* msg) {
    if (dir.empty() || !msg) return;
    std::wstring path = dir + L"\\MuseSound3DBox.diag";
    HANDLE f = CreateFileW(path.c_str(), FILE_APPEND_DATA, FILE_SHARE_READ,
                           nullptr, OPEN_ALWAYS, FILE_ATTRIBUTE_NORMAL, nullptr);
    if (f == INVALID_HANDLE_VALUE) return;
    std::string line = std::string(msg) + "\n";
    DWORD written = 0;
    WriteFile(f, line.data(), static_cast<DWORD>(line.size()), &written, nullptr);
    FlushFileBuffers(f);
    CloseHandle(f);
}

using namespace glsb;

constexpr const char* kPluginName = "MuseSound3DBox";
constexpr const char* kVersion = "0.2.3";
constexpr const char* kAuthor = "Muse/Juan (GPL-3.0, see README-BUILD.md)";

// --- Tiny JSON integer-field parser ---------------------------------------
// VISE delivers the .luau table as a JSON object, e.g.
//   {"inside":0,"distance":312,"lid":100,"pan":-12,"rear":40,"cmd":9}
// No JSON library is bundled with the VISE SDK, and this payload has a
// fixed shape, so a key search is enough. Returns false if no field parses.
bool json_int(std::string_view json, const char* key, int& out) {
    const std::string needle = std::string("\"") + key + "\"";
    const size_t at = json.find(needle);
    if (at == std::string_view::npos) return false;
    const size_t colon = json.find(':', at + needle.size());
    if (colon == std::string_view::npos) return false;
    size_t i = colon + 1;
    while (i < json.size() && (json[i] == ' ' || json[i] == '\t')) ++i;
    if (i >= json.size()) return false;
    char* end = nullptr;
    const long v = std::strtol(json.data() + i, &end, 10);
    if (end == json.data() + i) return false;
    out = static_cast<int>(v);
    return true;
}

// Extracts a short string field: {"cmd":"pause"} -> "pause".
// Same key-search approach as json_int (no JSON library bundled).
bool json_str(std::string_view json, const char* key, char* out, size_t cap) {
    const std::string needle = std::string("\"") + key + "\"";
    const size_t at = json.find(needle);
    if (at == std::string_view::npos) return false;
    const size_t colon = json.find(':', at + needle.size());
    if (colon == std::string_view::npos) return false;
    size_t i = colon + 1;
    while (i < json.size() && (json[i] == ' ' || json[i] == '\t')) ++i;
    if (i >= json.size() || json[i] != '"') return false;
    const size_t begin = i + 1;
    const size_t end = json.find('"', begin);
    if (end == std::string_view::npos || end - begin >= cap) return false;
    std::memcpy(out, json.data() + begin, end - begin);
    out[end - begin] = '\0';
    return true;
}

struct Plugin {
    vise::Host host{};
    vise_handle_t tick_handle{};
    vise_handle_t car_handle{};
    vise_handle_t spotify_handle{};  // v0.2: "glspotify:cmd" subscription
    bool registered = false;

    Config config{};
    Logger log;
    std::wstring dll_dir;

    CarState car{};
    std::unique_ptr<RingBuffer> ring;  // created in init (mutex: not assignable)
    SpotifyCapture capture{};
    SpatialDsp dsp{Config{}};
    BeatTracker beat{};
    WaveOut output{};

    std::thread audio_thread;
    std::atomic<bool> stopping{false};
    std::atomic<bool> audio_running{false};

    std::mutex beat_mutex;
    std::string pending_beat;  // set by the audio thread, emitted by the tick
    bool beat_pending = false;

    std::atomic<long long> last_status_ms{0};
    std::atomic<uint64_t> underruns_{0};  // v0.1.1: empty ring pops (stutter counter)
    bool logged_cmd0_hint = false;

    void log_line(const std::string& s) {
        if (config.log_level > 0) log.write(s);
        host.log(VISE_LOG_INFO, s);
    }

    // --- Activation --------------------------------------------------------
    void activate(const CarParams& p) {
        if (car.active.load(std::memory_order_acquire)) {
            car.store(p);
            return;
        }
        car.store(p);
        dsp.reset();
        beat.reset();
        if (ring) ring->clear();
        // v0.2: auto-start — if Spotify is not running, try to open it so
        // the user does not have to Alt-Tab out of the game first. Failure
        // is not fatal: the capture thread retries every 2 s (thread_main).
        capture.ensure_spotify_running();
        // v0.1.1: open the output and start capture BEFORE setting active.
        // The old order set active first, so the audio thread wrote silence
        // to a not-yet-open device and the log filled with "waveOut write
        // falhou (silencio)" at every activation.
        if (!capture.start(config, dll_dir,
                           [this](const float* stereo, size_t frames) {
                               if (ring) ring->push(stereo, frames);
                           },
                           &log)) {
            log_line("spotifybox: capture failed to start (Spotify not running?)");
        }
        if (!output.open()) {
            log_line("spotifybox: waveOut open failed; box will stay silent");
        } else {
            // v0.2.3: say where the box sound is going — the device is the
            // default at game start and does not follow a later switch.
            log_line("spotifybox: saida de audio: " + output.device_name());
            output.begin_ramp(true);
        }
        car.active.store(true, std::memory_order_release);
        log_line("spotifybox: Spotify na caixa ATIVADO (cmd 9)");
        host.emit_event("glmusic:status", "{\"text\":\"Spotify na caixa\"}",
                        VISE_EVENT_EMIT_NONE);
    }

    void deactivate(const char* reason) {
        if (!car.active.load(std::memory_order_acquire)) return;
        car.active.store(false, std::memory_order_release);
        output.reset();
        beat.reset();
        dsp.reset();
        if (ring) ring->clear();
        capture.stop();  // also restores the Spotify mixer volume
        char buf[160];
        std::snprintf(buf, sizeof buf, "spotifybox: Spotify na caixa DESLIGADO (%s)", reason);
        log_line(buf);
        host.emit_event("glmusic:status", "{\"text\":\"Spotify na caixa desligado\"}",
                        VISE_EVENT_EMIT_NONE);
    }

    // --- VISE event: glmusic:car -------------------------------------------
    void on_car(std::string_view payload) {
        CarParams p{};
        p.seen = std::chrono::steady_clock::now();
        int v = 0;
        if (!json_int(payload, "cmd", v)) {
            log_line("spotifybox: glmusic:car sem campo cmd (payload inesperado)");
            return;
        }
        p.cmd = v;
        json_int(payload, "inside", p.inside);
        json_int(payload, "distance", p.distance_cm);
        json_int(payload, "lid", p.lid_pct);
        json_int(payload, "pan", p.pan);
        json_int(payload, "rear", p.rear);

        if (p.cmd == 4) {  // stop (musicStop in the .luau)
            deactivate("cmd 4 do .luau");
            return;
        }
        if (p.cmd == 9) {  // Spotify-box update (v3 .luau only)
            activate(p);
            return;
        }
        // v0.2.1: cmd 5/6 = menu 89 "Volume -" / 90 "Volume +" (the .luau
        // emits these in Spotify mode; in folder mode they go to the MP3
        // player instead). Only when the Spotify box is active: adjust the
        // DSP user-volume multiplier in 0.1 steps, 0..1.5, and log it.
        // NOTE: the payload carries cmd only (no spatial fields), so do NOT
        // car.store(p) here — storing the zeroed defaults would clobber
        // the real distance/pan until the next cmd 9 (45 ms later).
        if (p.cmd == 5 || p.cmd == 6) {
            if (car.active.load(std::memory_order_acquire)) {
                const float v = dsp.adjust_user_volume(p.cmd == 6 ? 0.1f : -0.1f);
                char buf[64];
                std::snprintf(buf, sizeof buf, "spotifybox: volume Spotify %d%%",
                              static_cast<int>(std::lround(v * 100.f)));
                log_line(buf);
            }
            return;
        }
        if (p.cmd == 7 || p.cmd == 8) {  // folder modes 91-92: keep state
            if (car.active.load(std::memory_order_acquire)) car.store(p);
            return;
        }
        // cmd 0 = folder-MP3 update. Never activate on it: otherwise the
        // Spotify box would play over the folder player. With the v2 .luau
        // (no cmd 9) this plugin stays silent — by design; see BUILD-STATUS.
        if (!logged_cmd0_hint && !car.active.load(std::memory_order_acquire)) {
            logged_cmd0_hint = true;
            log_line("spotifybox: glmusic:car cmd 0 ignorado (use o .luau v3, que marca Spotify com cmd 9)");
        }
    }

    // --- VISE event: glspotify:cmd — media keys (v0.2) ----------------------
    // Payload from the .luau v3 (menu 85/86/87 while spotifyBox is active):
    // {"cmd":"pause"|"next"|"prev"}. Sends the matching Windows media key
    // with SendInput; the Spotify desktop app obeys it. "pause" toggles
    // play/pause. Gated on car.active so a stray event cannot toggle the
    // user's Spotify while the box source is off.
    void on_spotify_cmd(std::string_view payload) {
        char cmd[16]{};
        if (!json_str(payload, "cmd", cmd, sizeof cmd)) {
            log_line("spotifybox: glspotify:cmd sem campo cmd (esperado pause/next/prev)");
            return;
        }
        WORD vk = 0;
        const char* name = nullptr;
        if (std::strcmp(cmd, "pause") == 0) { vk = VK_MEDIA_PLAY_PAUSE; name = "pause (play/pause)"; }
        else if (std::strcmp(cmd, "next") == 0) { vk = VK_MEDIA_NEXT_TRACK; name = "next"; }
        else if (std::strcmp(cmd, "prev") == 0) { vk = VK_MEDIA_PREV_TRACK; name = "prev"; }
        else {
            log_line(std::string("spotifybox: glspotify:cmd desconhecido: ") + cmd);
            return;
        }
        if (!car.active.load(std::memory_order_acquire)) {
            log_line("spotifybox: media key ignorada (fonte Spotify inativa)");
            return;
        }
        INPUT in[2]{};
        in[0].type = INPUT_KEYBOARD;
        in[0].ki.wVk = vk;
        in[0].ki.dwFlags = KEYEVENTF_EXTENDEDKEY;
        in[1].type = INPUT_KEYBOARD;
        in[1].ki.wVk = vk;
        in[1].ki.dwFlags = KEYEVENTF_EXTENDEDKEY | KEYEVENTF_KEYUP;
        const UINT sent = SendInput(2, in, sizeof(INPUT));
        char buf[96];
        std::snprintf(buf, sizeof buf, "spotifybox: media key %s enviada (%u/2)",
                      name, sent);
        log_line(buf);
    }

    // --- VISE tick: watchdog + beat emission -------------------------------
    void on_tick(double /*dt*/) {
        if (stopping.load(std::memory_order_acquire)) return;
        // Emit a pending beat from the tick thread (synchronous emit is
        // only safe on the tick thread; the audio thread only queues it).
        std::string beat_payload;
        {
            std::lock_guard<std::mutex> lock(beat_mutex);
            if (beat_pending) {
                beat_payload = pending_beat;
                beat_pending = false;
            }
        }
        if (!beat_payload.empty())
            host.emit_event("glmusic:beat", beat_payload, VISE_EVENT_EMIT_NONE);

        if (!car.active.load(std::memory_order_acquire)) return;
        const CarParams p = car.snapshot();
        const long long seen_age =
            static_cast<long long>(std::chrono::duration_cast<std::chrono::milliseconds>(
                                       std::chrono::steady_clock::now() - p.seen)
                                       .count());
        const long long timeout_ms = p.inside == 1 ? 2500 : 400;
        if (seen_age > timeout_ms) {
            deactivate("timeout glmusic:car");
            return;
        }
        // Periodic status (every 10 s) so the log shows the box is alive.
        const long long now = CarState::now_ms();
        if (now - last_status_ms.load(std::memory_order_acquire) > 10000) {
            last_status_ms.store(now, std::memory_order_release);
            char buf[192];
            std::snprintf(buf, sizeof buf,
                          "spotifybox: ativo | dentro=%d dist=%.1f m tampa=%d%% pan=%d ganho=%.2f vol=%d%% audio=%s underruns=%llu",
                          p.inside, p.distance_cm / 100.0, p.lid_pct, p.pan,
                          dsp.current_gain(),
                          static_cast<int>(std::lround(dsp.user_volume() * 100.f)),
                          capture.has_audio() ? "sim" : "nao (Spotify pausado?)",
                          static_cast<unsigned long long>(underruns_.load(std::memory_order_acquire)));
            log_line(buf);
        }
    }

    // --- Audio thread: ring -> DSP -> beat -> waveOut -----------------------
    void audio_main() {
        constexpr size_t kB = WaveOut::kFramesPerBlock;  // v0.1.1: 960 (20 ms)
        std::vector<float> block(kB * 2);
        std::vector<float> pre_dsp(kB * 2);
        std::vector<int16_t> pcm(kB * 2);
        bool was_active = false;
        while (!stopping.load(std::memory_order_acquire)) {
            if (!car.active.load(std::memory_order_acquire)) {
                was_active = false;
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
                continue;
            }
            if (!was_active) {
                output.begin_ramp(false);  // warm ramp on (re)activation
                was_active = true;
            }
            const size_t got = ring ? ring->pop(block.data(), kB) : 0;
            if (got == 0) {
                // Underrun (Spotify paused / capture lagging): keep waveOut
                // fed with silence so it keeps time instead of stuttering.
                // Counted (v0.1.1) so the 10 s status line proves whether
                // the "cortando" is ring starvation.
                underruns_.fetch_add(1, std::memory_order_relaxed);
                if (!output.write_silence()) {
                    log_line("spotifybox: waveOut write falhou (silencio)");
                    std::this_thread::sleep_for(std::chrono::milliseconds(10));
                }
                continue;
            }
            if (got < kB) {
                // Partial block: pad the rest with silence and process what
                // arrived, instead of dropping a late packet.
                std::fill(block.begin() + got * 2, block.end(), 0.f);
            }
            // Beat from the PRE-DSP audio (music level, not spatial gain).
            std::memcpy(pre_dsp.data(), block.data(), block.size() * sizeof(float));
            if (beat.feed(pre_dsp.data(), kB, CarState::now_ms())) {
                std::lock_guard<std::mutex> lock(beat_mutex);
                pending_beat = beat.payload();
                beat_pending = true;
            }
            const CarParams p = car.snapshot();
            dsp.process(block.data(), kB, p, true);
            for (size_t i = 0; i < kB * 2; ++i)
                pcm[i] = static_cast<int16_t>(std::lround(
                    std::clamp(block[i], -0.98f, 0.98f) * 32767.0f));
            if (!output.write_block(pcm.data(), kB)) {
                log_line("spotifybox: waveOut write falhou");
                std::this_thread::sleep_for(std::chrono::milliseconds(10));
            }
        }
    }
};

Plugin g_plugin;

void VISE_CALL on_car_event(void* /*user*/, vise_str_view_t /*name*/,
                            vise_str_view_t payload) {
    try { g_plugin.on_car(vise::view(payload)); } catch (...) {}
}

void VISE_CALL on_tick(void* /*user*/, double dt_seconds) {
    try { g_plugin.on_tick(dt_seconds); } catch (...) {}
}

void VISE_CALL on_spotify_event(void* /*user*/, vise_str_view_t /*name*/,
                                vise_str_view_t payload) {
    try { g_plugin.on_spotify_cmd(vise::view(payload)); } catch (...) {}
}

}  // namespace

VISE_PLUGIN_ENTRY(const vise_host_api_v1* host, vise_plugin_info_v1* info) {
    // VISE examples (telemetry-hud, vise-console) wrap the entry in
    // try/catch: a C++ exception crossing the C ABI is UB and can kill the
    // host with __fastfail (exit -1073740791) instead of a clean error.
    try {
    vise::Host api(host);
    if (const auto st = api.check(); st != VISE_OK) return st;
    if (!info) return VISE_ERR_INVALID_ARG;
    if (g_plugin.registered) return VISE_ERR_ALREADY_REGISTERED;
    if (!api.has_events()) return VISE_ERR_NOT_SUPPORTED;

    g_plugin.dll_dir = dll_directory();
    diag_write(g_plugin.dll_dir, "diag: init start (dll_directory done)");
    std::string cfg_error;
    if (!load_config(g_plugin.dll_dir, g_plugin.config, &cfg_error)) {
        // Non-fatal: defaults stay in place; the log will note it.
        api.log(VISE_LOG_WARN, "MuseSound3DBox: ini nao lido (" + cfg_error + ")");
    }
    diag_write(g_plugin.dll_dir, "diag: load_config done");
    g_plugin.log.open(g_plugin.dll_dir);
    diag_write(g_plugin.dll_dir, "diag: log.open done");
    g_plugin.ring = std::make_unique<RingBuffer>(
        static_cast<size_t>(48000 * g_plugin.config.ring_ms / 1000));
    g_plugin.dsp.set_config(g_plugin.config);

    diag_write(g_plugin.dll_dir, "diag: ring+dsp done");
    if (const auto st = vise::fill_info(info, kPluginName, kVersion, kAuthor); st != VISE_OK)
        return st;
    diag_write(g_plugin.dll_dir, "diag: fill_info done");
    if (const auto st = api.register_tick(on_tick, nullptr, &g_plugin.tick_handle);
        st != VISE_OK)
        return st;
    diag_write(g_plugin.dll_dir, "diag: register_tick done");
    if (const auto st = api.subscribe_event("glmusic:car", on_car_event, nullptr,
                                            &g_plugin.car_handle);
        st != VISE_OK) {
        api.unregister_tick(g_plugin.tick_handle);
        return st;
    }
    // v0.2: media-key commands from the .luau v3 (menu 85/86/87).
    if (const auto st = api.subscribe_event("glspotify:cmd", on_spotify_event, nullptr,
                                            &g_plugin.spotify_handle);
        st != VISE_OK) {
        api.unsubscribe_event(g_plugin.car_handle);
        api.unregister_tick(g_plugin.tick_handle);
        return st;
    }

    diag_write(g_plugin.dll_dir, "diag: subscribe_event done");
    g_plugin.host = api;
    g_plugin.registered = true;
    g_plugin.audio_thread = std::thread(&Plugin::audio_main, &g_plugin);
    // v0.1.1: the audio thread must not be starved by the game — the 40 ms
    // output queue of v0.1 ran dry whenever the game hogged the CPU, which
    // is what "cortando/falhando" was. Time-critical + the 160 ms queue.
    SetThreadPriority(g_plugin.audio_thread.native_handle(), THREAD_PRIORITY_TIME_CRITICAL);
    g_plugin.audio_running.store(true);
    diag_write(g_plugin.dll_dir, "diag: audio thread started");
    g_plugin.log_line(
        "MuseSound3DBox v0.2.3 inicializado (Spotify na caixa; "
        "use o .luau v3 — cmd 9 — e desative o vi_radio.asi no teste)");
    diag_write(g_plugin.dll_dir, "diag: init OK");
    return VISE_OK;
    } catch (...) {
        return VISE_ERR_INTERNAL;
    }
}

VISE_PLUGIN_SHUTDOWN(const vise_host_api_v1* host) {
    try {
    if (!g_plugin.registered || host != g_plugin.host.get()) return;
    diag_write(g_plugin.dll_dir, "diag: shutdown start");
    g_plugin.log.write("spotifybox: shutdown start");
    // Order matters: stop the audio thread first (it reads g_plugin), then
    // the capture (restores the Spotify mixer), then waveOut, then the
    // VISE registrations.
    g_plugin.stopping.store(true, std::memory_order_release);
    if (g_plugin.audio_thread.joinable()) g_plugin.audio_thread.join();
    g_plugin.audio_running.store(false);
    g_plugin.capture.stop();
    g_plugin.output.close();
    if (vise_handle_valid(g_plugin.car_handle))
        g_plugin.host.unsubscribe_event(g_plugin.car_handle);
    if (vise_handle_valid(g_plugin.spotify_handle))
        g_plugin.host.unsubscribe_event(g_plugin.spotify_handle);
    if (vise_handle_valid(g_plugin.tick_handle))
        g_plugin.host.unregister_tick(g_plugin.tick_handle);
    diag_write(g_plugin.dll_dir, "diag: shutdown end");
    g_plugin.log.write("spotifybox: shutdown end");
    g_plugin.log_line("MuseSound3DBox encerrado");
    g_plugin.log.close();
    g_plugin.host = vise::Host{};
    g_plugin.registered = false;
    } catch (...) {
        // Never let an exception cross the shutdown ABI boundary.
    }
}
