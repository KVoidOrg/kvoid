#ifndef KVOID_HHDM_H
#define KVOID_HHDM_H

#include <stddef.h>

extern uintptr_t hhdm_offset;

static inline void *phys_to_virt(uintptr_t phys)
{
    return (void*)(phys + hhdm_offset);
}

static inline void *virt_to_phys(uintptr_t virt)
{
    return (void*)(virt - hhdm_offset);
}

#endif
