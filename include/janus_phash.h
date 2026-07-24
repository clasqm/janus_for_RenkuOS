/**
 * @file janus_phash.h
 * @brief SHA-256 and SIMD dHash Perceptual Hashing Engine.
 */

#ifndef JANUS_PHASH_H
#define JANUS_PHASH_H

#include "janus.h"

std::string janus_compute_sha256(const std::string &filepath);
uint64_t janus_compute_dhash(const std::string &filepath);
bool janus_compute_dhash_and_color(const std::string &filepath, uint64_t &out_dhash, bool &out_is_monochrome);

static inline int janus_hamming_distance(uint64_t hash1, uint64_t hash2) {
#if defined(__GNUC__) || defined(__clang__)
    return __builtin_popcountll(hash1 ^ hash2);
#elif defined(_MSC_VER) && defined(_M_X64)
    return (int)__popcnt64(hash1 ^ hash2);
#else
    uint64_t v = hash1 ^ hash2;
    int c = 0;
    for (c = 0; v; c++) {
        v &= v - 1;
    }
    return c;
#endif
}

#endif // JANUS_PHASH_H
