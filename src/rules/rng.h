#pragma once

#include <cstdint>

namespace rules {

// Small deterministic generator (splitmix64). The standard library's
// distributions differ between platforms, which would make tests and
// behaviour vary; this does not.
class Rng {
public:
    explicit Rng(std::uint64_t seed) : state_(seed) {}

    std::uint64_t next() {
        std::uint64_t z = (state_ += 0x9E3779B97F4A7C15ull);
        z = (z ^ (z >> 30)) * 0xBF58476D1CE4E5B9ull;
        z = (z ^ (z >> 27)) * 0x94D049BB133111EBull;
        return z ^ (z >> 31);
    }

    // Uniform in [0, 1).
    float unit() { return static_cast<float>(next() >> 40) / static_cast<float>(1 << 24); }

    // Uniform in [lo, hi).
    float range(float lo, float hi) { return lo + (hi - lo) * unit(); }

    bool chance(float probability) { return unit() < probability; }

private:
    std::uint64_t state_;
};

}  // namespace rules
