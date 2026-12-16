#include "SoundFX.h"
#include <algorithm>
#include <cmath>
#include <cstdint>
#include <fstream>
#include <random>
#include <string>
#include <vector>

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#endif

namespace {

constexpr int RATE = 22050;
constexpr double PI = 3.14159265358979323846;

// Scales the samples to a safe volume and wraps them in a 16-bit mono WAV.
std::vector<char> makeWav(const std::vector<double>& s) {
    double peak = 0.0;
    for (double v : s) peak = std::max(peak, std::fabs(v));
    const double gain = peak > 0 ? 0.85 * 32767 / peak : 0.0;

    std::vector<char> out;
    auto text = [&](const char* t) { out.insert(out.end(), t, t + 4); };
    auto num = [&](std::uint32_t v, int bytes) {
        for (int i = 0; i < bytes; ++i) out.push_back(static_cast<char>((v >> (8 * i)) & 0xFF));
    };
    const auto dataSize = static_cast<std::uint32_t>(s.size() * 2);
    text("RIFF"); num(36 + dataSize, 4); text("WAVE");
    text("fmt "); num(16, 4); num(1, 2); num(1, 2); num(RATE, 4); num(RATE * 2, 4); num(2, 2); num(16, 2);
    text("data"); num(dataSize, 4);
    for (double v : s) num(static_cast<std::uint16_t>(static_cast<std::int16_t>(v * gain)), 2);
    return out;
}

std::vector<char> winSound() {
    // One soft pop, a rising chime melody, and quiet falling confetti.
    const double length = 2.4;
    std::vector<double> s(static_cast<size_t>(length * RATE), 0.0);
    std::mt19937 rng(11);
    std::uniform_real_distribution<double> unit(0.0, 1.0);
    auto at = [&](double t) { return static_cast<size_t>(t * RATE); };

    // Pop: a sharp crack plus a punchy thump (both audible on small speakers).
    double phase = 0.0, low = 0.0;
    for (size_t i = 0; i < RATE / 5; ++i) {
        const double t = static_cast<double>(i) / RATE;
        const double noise = unit(rng) * 2 - 1;
        low += 0.15 * (noise - low);
        phase += 2 * PI * (110 + 450 * std::exp(-t / 0.02)) / RATE;
        s[i] += 2.2 * (noise - low) * std::exp(-t / 0.010)
              + 1.6 * std::sin(phase) * std::exp(-t / 0.07);
    }

    // Chimes: C5 E5 G5 C6 with bell-like overtones.
    const double freq[] = {523.25, 659.25, 783.99, 1046.5};
    for (int n = 0; n < 4; ++n) {
        const double start = 0.12 + 0.11 * n;
        const double ring = (n == 3) ? 1.6 : 0.7;
        for (size_t i = 0; i < at(ring) && at(start) + i < s.size(); ++i) {
            const double t = static_cast<double>(i) / RATE;
            const double f = freq[n];
            const double bell = std::sin(2 * PI * f * t)
                              + 0.4 * std::sin(2 * PI * f * 2.0 * t) * std::exp(-t / 0.25)
                              + 0.2 * std::sin(2 * PI * f * 3.01 * t) * std::exp(-t / 0.12);
            s[at(start) + i] += 0.6 * bell * std::min(1.0, t / 0.004) * std::exp(-t / (ring / 3.5));
        }
    }

    // Confetti: very quiet, soft rustle that fades out.
    double soft = 0.0;
    for (size_t i = 0; i < at(1.2); ++i) {
        const double t = static_cast<double>(i) / RATE;
        const double noise = unit(rng) * 2 - 1;
        soft += 0.3 * (noise - soft);
        const double flutter = 0.5 + 0.5 * std::sin(2 * PI * 17 * t);
        s[at(0.05) + i] += 0.12 * (noise - soft) * flutter * flutter * std::exp(-t / 0.5);
    }

    // Make it loud: soft-clip (like a compressor) so quiet parts come up too.
    for (double& v : s) v = std::tanh(1.8 * v);

    const size_t fade = RATE / 4;
    for (size_t i = 0; i < fade; ++i) s[s.size() - 1 - i] *= static_cast<double>(i) / fade;
    return makeWav(s);
}

std::vector<char> loseSound() {
    // Four falling trombone notes; the last one is long and wobbly.
    const double notes[] = {233.1, 220.0, 207.7, 196.0};
    const double times[] = {0.40, 0.40, 0.40, 1.50};
    std::vector<double> s;

    for (int n = 0; n < 4; ++n) {
        const size_t count = static_cast<size_t>(times[n] * RATE);
        double phase = 0.0, low1 = 0.0, low2 = 0.0;
        for (size_t i = 0; i < count; ++i) {
            const double t = static_cast<double>(i) / RATE;
            double f = notes[n];
            if (n == 3) f *= (1.0 - 0.06 * t / times[n]) * (1.0 + 0.035 * std::sin(2 * PI * 5.5 * t));
            phase += f / RATE;
            const double saw = 2.0 * (phase - std::floor(phase + 0.5));

            // Opening and closing the filter gives the "wah".
            const double wah = (n < 3) ? std::sin(PI * t / times[n])
                                       : 0.55 + 0.45 * std::sin(2 * PI * 5.5 * t - PI / 2);
            const double cutoff = 250 + 1500 * wah;
            const double a = 1.0 - std::exp(-2 * PI * cutoff / RATE);
            low1 += a * (saw - low1);
            low2 += a * (low1 - low2);

            const double env = std::min({1.0, t / 0.04, (times[n] - t) / (n == 3 ? 0.4 : 0.06)});
            s.push_back(low2 * env);
        }
        s.insert(s.end(), RATE / 25, 0.0);  // short gap between notes
    }
    return makeWav(s);
}

void play(const wchar_t* file, const std::vector<char>& generated) {
#ifdef _WIN32
    // Prefer a real recording placed next to the program.
    wchar_t exe[MAX_PATH] = {};
    GetModuleFileNameW(nullptr, exe, MAX_PATH);
    std::wstring path(exe);
    path = path.substr(0, path.find_last_of(L"\\/") + 1) + file;

    if (GetFileAttributesW(path.c_str()) != INVALID_FILE_ATTRIBUTES)
        PlaySoundW(path.c_str(), nullptr, SND_FILENAME | SND_ASYNC | SND_NODEFAULT);
    else
        PlaySoundW(reinterpret_cast<LPCWSTR>(generated.data()), nullptr,
                   SND_MEMORY | SND_ASYNC | SND_NODEFAULT);
#else
    (void)file;
    (void)generated;
#endif
}

}  // namespace

namespace SoundFX {

// The buffers are static because asynchronous playback keeps reading them.
void playWin() {
    static const std::vector<char> wav = winSound();
    play(L"win.wav", wav);
}

void playLose() {
    static const std::vector<char> wav = loseSound();
    play(L"lose.wav", wav);
}

void stop() {
#ifdef _WIN32
    PlaySoundW(nullptr, nullptr, 0);
#endif
}

}  // namespace SoundFX
