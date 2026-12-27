#ifndef KVOID_PMM_H
#define KVOID_PMM_H

#include <stdint.h>
#include <stddef.h>
#include <stdbool.h>
#include <limine.h>

int pmm_init(struct limine_memmap_response *memmap);
int pmm_alloc_page(uintptr_t *out_phys);
int pmm_free_page(uintptr_t address);

#endif
