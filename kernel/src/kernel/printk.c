#include <kernel/printk.h>
#include <lib/printf.h>

int printk(int level, const char *format, ...)
{
    switch (level) {
        case LOG_OK:
            printf(" \033[92m*\033[39m ");
            break;
        case LOG_INFO:
            printf(" \033[96m+\033[39m ");
            break;
        case LOG_WARN:
            printf(" \033[93m-\033[39m ");
            break;
        case LOG_FAIL:
            printf(" \033[91m!\033[39m ");
            break;
    }

    va_list va;
    va_start(va, format);
    char buffer[2048];
    const int ret = vsnprintf(buffer, sizeof(buffer), format, va);
    va_end(va);

    printf("%s", buffer);

    return ret;
}
