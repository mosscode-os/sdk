/* Minimal runtime for Mosscode WebAssembly apps (no libc). */
#include "mosscode.h"

void *memcpy(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    while (n--) {
        *d++ = *s++;
    }
    return dst;
}

void *memmove(void *dst, const void *src, size_t n)
{
    unsigned char *d = dst;
    const unsigned char *s = src;
    if (d < s) {
        while (n--) {
            *d++ = *s++;
        }
    } else {
        while (n--) {
            d[n] = s[n];
        }
    }
    return dst;
}

void *memset(void *dst, int c, size_t n)
{
    unsigned char *d = dst;
    while (n--) {
        *d++ = (unsigned char)c;
    }
    return dst;
}

size_t strlen(const char *s)
{
    size_t n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

char *mc_itoa(int32_t v, char *buf)
{
    char tmp[12];
    int i = 0;
    uint32_t u = v < 0 ? (uint32_t)(-(int64_t)v) : (uint32_t)v;
    do {
        tmp[i++] = (char)('0' + u % 10);
        u /= 10;
    } while (u);
    int j = 0;
    if (v < 0) {
        buf[j++] = '-';
    }
    while (i) {
        buf[j++] = tmp[--i];
    }
    buf[j] = '\0';
    return buf;
}

char *mc_strlcat(char *dst, const char *src, size_t size)
{
    size_t d = strlen(dst);
    while (*src && d + 1 < size) {
        dst[d++] = *src++;
    }
    if (d < size) {
        dst[d] = '\0';
    }
    return dst;
}
