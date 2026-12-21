#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>
#include <stdnoreturn.h>
#include <limine.h>

#include <drivers/video/earlycon.h>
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

    // We're done, just hang...
    hcf();
}
