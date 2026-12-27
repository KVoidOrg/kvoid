#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>
#include <limine.h>

#include <arch/mmu.h>
#include <drivers/video/earlycon.h>
#include <lib/string.h>
#include <mm/hhdm.h>
#include <mm/pmm/pmm.h>
#include <mm/vmm/paging.h>
#include <kernel/printk.h>

__attribute__((used, section(".limine_requests")))
static volatile uint64_t limine_base_revision[] = LIMINE_BASE_REVISION(6);

// Limine requests should be placed within the requests section, and marked
// with the used attribute so the compiler doesn't optimize them away.
__attribute__((used, section(".limine_requests")))
static volatile struct limine_framebuffer_request framebuffer_request = {
    .id = LIMINE_FRAMEBUFFER_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_hhdm_request hhdm_request = {
    .id = LIMINE_HHDM_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_memmap_request memmap_request = {
    .id = LIMINE_MEMMAP_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests")))
static volatile struct limine_executable_address_request exec_addr_request = {
    .id = LIMINE_EXECUTABLE_ADDRESS_REQUEST_ID,
    .revision = 0
};

__attribute__((used, section(".limine_requests_start")))
static volatile uint64_t limine_requests_start_marker[] =
    LIMINE_REQUESTS_START_MARKER;

__attribute__((used, section(".limine_requests_end")))
static volatile uint64_t limine_requests_end_marker[] =
    LIMINE_REQUESTS_END_MARKER;

// Halt and catch fire function.
static noreturn void hcf(void)
{
    for (;;) {
#if defined(__x86_64__)
        asm volatile ("hlt" ::: "memory");
#elif defined(__aarch64__) || defined(__riscv)
        asm volatile ("wfi" ::: "memory");
#elif defined(__loongarch64)
        asm volatile ("idle 0" ::: "memory");
#endif
    }
}

uintptr_t hhdm_offset;

void kernel_main(void)
{
    if (LIMINE_BASE_REVISION_SUPPORTED(limine_base_revision) == false) {
        hcf();
    }

    // Ensure we got a framebuffer.
    if (framebuffer_request.response == NULL
     || framebuffer_request.response->framebuffer_count < 1) {
        hcf();
    }

    struct limine_framebuffer_response *fb_response =
        framebuffer_request.response;

    if (earlycon_init(fb_response) < 0) {
        hcf();
    }

    printk(LOG_OK, "KVoid booted successfully.\n");

    if (hhdm_request.response == NULL) {
        printk(LOG_FAIL, "Unable to obtain the hhdm.\n");
        hcf();
    }

    struct limine_hhdm_response *hhdm =
        hhdm_request.response;
    
    hhdm_offset = hhdm->offset;

    if (memmap_request.response == NULL) {
        printk(LOG_FAIL, "Unable to obtain the memory map.\n");
        hcf();
    }

    struct limine_memmap_response *memmap =
        memmap_request.response;

    if (pmm_init(memmap) < 0) {
        printk(LOG_FAIL, "Unable to initialize PMM.\n");
        hcf();
    }

    printk(LOG_OK, "PMM initialized.\n");

    struct limine_executable_address_response *exec_addr =
        exec_addr_request.response;

    if (exec_addr == NULL) {
        printk(LOG_FAIL, "Unable to obtain executable address.\n");
        hcf();
    }

    if (paging_init(memmap, exec_addr) < 0) {
        printk(LOG_FAIL, "Unable to initialize paging.\n");
        hcf();
    }

    printk(LOG_OK, "Paging initialized.\n");

    char *phys_page = NULL;
    if (pmm_alloc_page((uintptr_t*)&phys_page) < 0) {
        printk(LOG_FAIL, "Unable to allocate test page.\n");
        hcf();
    }

    uintptr_t virt = 0x0ADC0FFEE000;

    memcpy(phys_to_virt((uintptr_t)phys_page), "Hello world from mapped page.\n", 31);
    if (paging_map(
            kernel_pagetable, virt, (uintptr_t)phys_page,
            MAP_READ | MAP_WRITE) < 0) {
                printk(LOG_FAIL, "Unable to map test page.\n");
                hcf();
            }

    printk(LOG_OK, "Mapped page %p to %p: %s", phys_page, virt, (char*)virt);

    // We're done, just hang...
    hcf();
}
