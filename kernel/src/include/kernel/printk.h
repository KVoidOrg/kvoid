#ifndef KVOID_PRINTK_H
#define KVOID_PRINTK_H

#include <stdint.h>

enum { LOG_OK, LOG_INFO, LOG_WARN, LOG_FAIL };

int printk(int level, const char *format, ...);

#endif