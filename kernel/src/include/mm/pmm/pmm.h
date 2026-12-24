#ifndef PMM_H
#define PMM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>

#define PAGE_SIZE 4096ULL

bool pmm_init(
    struct limine_memmap_response *memmap,
    struct limine_hhdm_response *hhdm
);
bool pmm_alloc_page(uint64_t *out_phys);
bool pmm_free_page(uint64_t address);

#endif
