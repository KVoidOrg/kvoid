#ifndef KVOID_PAGING_H
#define KVOID_PAGING_H

#include <stdint.h>
#include <stddef.h>
#include <limine.h>

struct pagetable_t {
    uintptr_t *top_level;
};

extern struct pagetable_t *kernel_pagetable;

int paging_init(
    struct limine_memmap_response *memmap,
    struct limine_executable_address_response *exec_addr
);

int paging_map(
    struct pagetable_t *table,
    uintptr_t virt, uintptr_t phys,
    uintptr_t flags
);

#endif
