#include <drivers/video/earlycon.h>
#include <drivers/tty/flanterm.h>
#include <drivers/video/flanterm/fb.h>

static struct flanterm_context *ft_ctx;

int earlycon_init(struct limine_framebuffer_response *fb_response)
{
    if (fb_response == NULL || fb_response->framebuffer_count < 1) {
        return -1;
    }

    struct limine_framebuffer *fb = fb_response->framebuffers[0];

    ft_ctx = flanterm_fb_init(
        NULL,
        NULL,
        fb->address, fb->width, fb->height, fb->pitch,
        fb->red_mask_size, fb->red_mask_shift,
        fb->green_mask_size, fb->green_mask_shift,
        fb->blue_mask_size, fb->blue_mask_shift,
        NULL,
        NULL, NULL,
        NULL, NULL,
        NULL, NULL,
        NULL, 0, 0, 1,
        0, 0,
        0,
        0,
        true
    );

    if (ft_ctx == NULL) {
        return -1;
    }

    return 0;
}

void _putchar(char character)
{
    if (character == '\n') {
        const char tmp[] = { '\n', '\r' };
        flanterm_write(ft_ctx, tmp, 2);

        return;
    }

    const char tmp[] = { character };
    flanterm_write(ft_ctx, tmp, 1);
}