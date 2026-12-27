#ifndef KVOID_X86_64_MMU_H
#define KVOID_X86_64_MMU_H

#include <stdint.h>
#include <stddef.h>

#define PAGE_SIZE 4096

#define MAP_READ 1
#define MAP_WRITE 2
#define MAP_USER 4
#define MAP_NX (1ull << 63)

#define PAGE_MASK (0x000FFFFFFFFFF000)

#endif
