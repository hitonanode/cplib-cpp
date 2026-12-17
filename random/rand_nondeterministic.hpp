#pragma once
#include <cassert>
#include <chrono>
#include <cmath>
#include <cstdint>
#include <random>

struct RNGMt19937 {
    using lint = long long;
    std::mt19937 mt;
    RNGMt19937(long long seed) : mt(seed) {}
    lint operator()(lint x) { // [0, x)
        assert(x > 0);
        return this->operator()(0, x);
    }
    lint operator()(lint l, lint r) {
        assert(l < r);
        std::uniform_int_distribution<lint> d(l, r - 1);
        return d(mt);
    }
};
// RNGMt19937 rnd(123456789);
// RNGMt19937 rnd(std::chrono::steady_clock::now().time_since_epoch().count());

// Fast random number generator based on xoshiro256++.
struct FastRNG {
    using ull = unsigned long long;
    ull s[4];

    static ull rotl(ull x, int k) { return (x << k) | (x >> (64 - k)); }

    static ull splitmix64(ull &x) {
        ull z = (x += 0x9e3779b97f4a7c15ULL);
        z = (z ^ (z >> 30)) * 0xbf58476d1ce4e5b9ULL;
        z = (z ^ (z >> 27)) * 0x94d049bb133111ebULL;
        return z ^ (z >> 31);
    }

    FastRNG(ull seed) {
        for (auto &x : s) x = splitmix64(seed);
    }

    ull next_u64() {
        ull res = rotl(s[0] + s[3], 23) + s[0];
        ull t = s[1] << 17;

        s[2] ^= s[0];
        s[3] ^= s[1];
        s[1] ^= s[2];
        s[0] ^= s[3];

        s[2] ^= t;
        s[3] = rotl(s[3], 45);

        return res;
    }

    uint32_t next_u32() { return next_u64() >> 32; }

    // [0, n)
    uint32_t operator()(uint32_t n) {
        assert(n > 0);
        return (uint64_t(next_u32()) * n) >> 32;
    }

    // [l, r)
    int operator()(int l, int r) {
        assert(l < r);
        uint32_t width = uint64_t(int64_t(r) - int64_t(l));
        return int(int64_t(l) + (*this)(width));
    }

    uint16_t next_u16() { return next_u64() >> 48; }

    // Uniform random integer in [l, r)
    int rand_i32(int l, int r) { return int(rand_i64(l, r)); }

    // Uniform random integer in [l, r)
    // Unbiased for any width (Lemire's method)
    int64_t rand_i64(int64_t l, int64_t r) {
        assert(l < r);
        const uint64_t width = uint64_t(r) - uint64_t(l);
        unsigned __int128 prod = (unsigned __int128)next_u64() * width;
        if (uint64_t(prod) < width) {
            const uint64_t threshold = -width % width; // 2^64 mod width
            while (uint64_t(prod) < threshold) prod = (unsigned __int128)next_u64() * width;
        }
        return int64_t(uint64_t(l) + uint64_t(prod >> 64));
    }

    // Uniform random real number in [l, r)
    double rand_double(double l, double r) {
        assert(l < r);
        assert(std::isfinite(r - l));
        while (true) {
            const double ret = l + (r - l) * ((next_u64() >> 11) * 0x1.0p-53);
            if (ret < r) return ret; // `ret` may be rounded up to `r`
        }
    }
};
inline FastRNG rnd(123456789);
// FastRNG rnd(std::chrono::steady_clock::now().time_since_epoch().count());
