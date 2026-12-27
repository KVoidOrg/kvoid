#ifndef KVOID_BITMAP_H
#define KVOID_BITMAP_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

static inline void bitmap_set(uint8_t *bitmap, uint64_t bit)
{
    bitmap[bit / 8] |= (uint8_t)(1U << (bit % 8));
}

static inline void bitmap_clear(uint8_t *bitmap, uint64_t bit)
{
    bitmap[bit / 8] &= (uint8_t)~(1U << (bit % 8));
}

static inline bool bitmap_test(const uint8_t *bitmap, uint64_t bit)
{
    return (bitmap[bit / 8] & (uint8_t)(1U << (bit % 8))) != 0;
}

#endif
