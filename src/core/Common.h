// Chordilius core — shared helpers. No external dependencies.
#pragma once

#include <algorithm>
#include <array>
#include <atomic>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <vector>

namespace chd
{
constexpr float kPi    = 3.14159265358979323846f;
constexpr float kTwoPi = 6.28318530717958647692f;

template <typename T>
inline T clampv (T v, T lo, T hi) { return v < lo ? lo : (v > hi ? hi : v); }

inline float midiToHz (float note) { return 440.0f * std::pow (2.0f, (note - 69.0f) / 12.0f); }
inline float dbToGain (float db)   { return std::pow (10.0f, db * 0.05f); }
inline int   mod12 (int v)         { int m = v % 12; return m < 0 ? m + 12 : m; }

/** Small, fast xorshift generator (deterministic, allocation free). */
struct Rng
{
    uint32_t s = 0x2545F491u;
    void seed (uint32_t v)   { s = v ? v : 0x2545F491u; }
    uint32_t next()          { s ^= s << 13; s ^= s >> 17; s ^= s << 5; return s; }
    float uni()              { return (float) (next() >> 8) * (1.0f / 16777216.0f); }   // 0..1
    float bip()              { return uni() * 2.0f - 1.0f; }                             // -1..1
};

/** Shared sine lookup (linear interpolation). Phase is in cycles. */
struct SineTable
{
    static constexpr int kSize = 4096;
    float t[kSize + 1];
    SineTable() { for (int i = 0; i <= kSize; ++i) t[i] = std::sin (kTwoPi * (float) i / (float) kSize); }
    inline float operator() (float phase) const
    {
        phase -= std::floor (phase);
        const float f = phase * (float) kSize;
        const int i = (int) f;
        const float a = f - (float) i;
        return t[i] + (t[i + 1] - t[i]) * a;
    }
};
const SineTable& sineTable();
inline float fastSin (float cycles) { return sineTable() (cycles); }

/** One-pole smoother for control values. */
struct Smooth
{
    float z = 0.0f, coef = 0.01f;
    void setTime (float seconds, float sampleRate) { coef = 1.0f - std::exp (-1.0f / std::max (1.0f, seconds * sampleRate)); }
    void reset (float v) { z = v; }
    inline float tick (float target) { z += (target - z) * coef; return z; }
};

/** Single-producer / single-consumer lock-free queue for small POD messages. */
template <typename T, int Capacity>
class SpscQueue
{
public:
    bool push (const T& v)
    {
        const int w = writePos.load (std::memory_order_relaxed);
        const int next = (w + 1) % Capacity;
        if (next == readPos.load (std::memory_order_acquire)) return false;
        items[(size_t) w] = v;
        writePos.store (next, std::memory_order_release);
        return true;
    }
    bool pop (T& out)
    {
        const int r = readPos.load (std::memory_order_relaxed);
        if (r == writePos.load (std::memory_order_acquire)) return false;
        out = items[(size_t) r];
        readPos.store ((r + 1) % Capacity, std::memory_order_release);
        return true;
    }
private:
    std::array<T, (size_t) Capacity> items {};
    std::atomic<int> writePos { 0 }, readPos { 0 };
};
} // namespace chd
