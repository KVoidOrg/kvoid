#ifndef KVOID_EARLYCON_H
#define KVOID_EARLYCON_H

#include <stdint.h>
#include <limine.h>

int earlycon_init(struct limine_framebuffer_response *fb_response);

#endif