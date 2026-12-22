#ifndef BITMAP_H
#define BITMAP_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>

static inline void bitmap_set(uint8_t *bitmap, size_t bit)
{
    bitmap[bit / 8] |= (1 << (bit % 8));
}

static inline void bitmap_clear(uint8_t *bitmap, size_t bit)
{
    bitmap[bit / 8] &= ~(1 << (bit % 8));
}

static inline bool bitmap_test(uint8_t *bitmap, size_t bit)
{
    return bitmap[bit / 8] & (1 << (bit % 8));
}

#endif
