#include "bloom_filter.h"
#include <stdio.h>
#include <stdlib.h>

uint64_t calc_hash(const char* str, uint64_t modulus, uint64_t seed) {
    uint64_t value = 0;
    uint64_t multiplier = ((seed * seed) % modulus + 7) % modulus;
    for (int i = 0; str[i] != '\0'; ++i) {
        value = ((value * multiplier) % modulus + str[i]) % modulus;
    }
    return value;
}

void bloom_init(struct BloomFilter* bloom_filter, uint64_t set_size, hash_fn_t hash_fn, uint64_t hash_fn_count) {
    bloom_filter->set = calloc(set_size, 1);
    bloom_filter->set_size = set_size;
    bloom_filter->hash_fn = hash_fn;
    bloom_filter->hash_fn_count = hash_fn_count;
}

void bloom_destroy(struct BloomFilter* bloom_filter) {
    free(bloom_filter->set);
    bloom_filter->set = NULL;
}

void bloom_insert(struct BloomFilter* bloom_filter, Key key) {
    uint64_t seed = 113ULL;
    for (uint64_t i = 0; i < bloom_filter->hash_fn_count; ++i) {
        uint64_t bit_place = bloom_filter->hash_fn(key, bloom_filter->set_size, seed + i);
        uint64_t bit_pos_in_idx = bit_place % 64;
        uint64_t idx = bit_place / 64;
        bloom_filter->set[idx] |= (1ULL << bit_pos_in_idx);
    }
}

bool bloom_check(struct BloomFilter* bloom_filter, Key key) {
    uint64_t seed = 113ULL;
    for (uint64_t i = 0; i < bloom_filter->hash_fn_count; ++i) {
        uint64_t bit_place = bloom_filter->hash_fn(key, bloom_filter->set_size, seed + i);
        uint64_t bit_pos_in_idx = bit_place % 64;
        uint64_t idx = bit_place / 64;
        uint64_t value = bloom_filter->set[idx] & (1ULL << bit_pos_in_idx);
        if ((value & (1ULL << bit_pos_in_idx)) == 0ULL) {
            return false;
        }
    }
    return true;
}
