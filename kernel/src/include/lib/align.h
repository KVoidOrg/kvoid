#ifndef KVOID_ALIGN_H
#define KVOID_ALIGN_H

// Only works for powers of 2
static inline uintptr_t align_up(uintptr_t value, uintptr_t alignment)
{
    return (value + alignment - 1) & ~(alignment - 1);
}

static inline uintptr_t align_down(uintptr_t value, uintptr_t alignment)
{
    return ((value / alignment) * alignment);
}


#endif
