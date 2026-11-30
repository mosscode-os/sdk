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

const char *mc_tr(const char *key)
{
    static char bufs[8][160];
    static unsigned next;
    char *b = bufs[next++ % 8];
    mc_text(key, b, sizeof(bufs[0]));
    return b;
}

/* Appends n bytes of s, cut at a UTF-8 boundary; 0 once full. */
static int append(char *buf, size_t size, size_t *len, const char *s, size_t n)
{
    size_t room = size - 1 - *len;
    int fits = n <= room;
    if (!fits) {
        n = room;
        while (n > 0 && ((unsigned char)s[n] & 0xC0) == 0x80) {
            n--;
        }
    }
    memcpy(buf + *len, s, n);
    *len += n;
    buf[*len] = '\0';
    return fits;
}

size_t mc_text_fmtv(char *buf, size_t size, const char *tmpl, const char *const *args, size_t n)
{
    if (!buf || !size) {
        return 0;
    }
    size_t len = 0;
    buf[0] = '\0';
    for (const char *p = tmpl; p && *p;) {
        const char *b = p;
        while (*b && !(b[0] == '{' && b[1] >= '1' && b[1] <= '9' && b[2] == '}')) {
            b++;
        }
        if (!append(buf, size, &len, p, (size_t)(b - p)) || !*b) {
            break;
        }
        size_t i = (size_t)(b[1] - '0');
        const char *a = i <= n && args ? args[i - 1] : 0;
        if (a && !append(buf, size, &len, a, strlen(a))) {
            break;
        }
        p = b + 3;
    }
    return len;
}
