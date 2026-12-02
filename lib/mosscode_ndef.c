/* NDEF helpers (see include/mosscode_ndef.h). No libc: small loops instead. */
#include "mosscode_ndef.h"

#define HDR_MB 0x80
#define HDR_ME 0x40
#define HDR_CF 0x20
#define HDR_SR 0x10
#define HDR_IL 0x08
#define HDR_TNF 0x07

/* URI identifier codes 0x01..0x23 (NFC Forum URI RTD, table 3). */
static const char *const s_prefixes[] = {
    "",
    "http://www.",
    "https://www.",
    "http://",
    "https://",
    "tel:",
    "mailto:",
    "ftp://anonymous:anonymous@",
    "ftp://ftp.",
    "ftps://",
    "sftp://",
    "smb://",
    "nfs://",
    "ftp://",
    "dav://",
    "news:",
    "telnet://",
    "imap:",
    "rtsp://",
    "urn:",
    "pop:",
    "sip:",
    "sips:",
    "tftp:",
    "btspp://",
    "btl2cap://",
    "btgoep://",
    "tcpobex://",
    "irdaobex://",
    "file://",
    "urn:epc:id:",
    "urn:epc:tag:",
    "urn:epc:pat:",
    "urn:epc:raw:",
    "urn:epc:",
    "urn:nfc:",
};
#define PREFIX_N (sizeof(s_prefixes) / sizeof(s_prefixes[0]))

static size_t n_len(const char *s)
{
    size_t n = 0;
    while (s[n]) {
        n++;
    }
    return n;
}

static void n_copy(void *dst, const void *src, size_t n)
{
    uint8_t *d = (uint8_t *)dst;
    const uint8_t *s = (const uint8_t *)src;
    while (n--) {
        *d++ = *s++;
    }
}

/* True if the @p n bytes at @p a equal @p b's first @p n characters. */
static bool n_starts(const void *a, const char *b, size_t n)
{
    const uint8_t *p = (const uint8_t *)a;
    for (size_t i = 0; i < n; i++) {
        if (p[i] != (uint8_t)b[i] || !b[i]) {
            return false;
        }
    }
    return true;
}

mc_err_t mc_ndef_next(const uint8_t *msg, size_t len, size_t *pos, mc_ndef_record_t *out)
{
    if (!msg || !pos || !out) {
        return MC_ERR_INVALID_ARG;
    }
    size_t p = *pos;
    if (p >= len) {
        return MC_ERR_NOT_FOUND;
    }
    uint8_t hdr = msg[p++];
    if (hdr & HDR_CF) {
        return MC_ERR_NOT_SUPPORTED;
    }
    if (p >= len) {
        return MC_ERR_INVALID_ARG;
    }
    mc_ndef_record_t r = {.tnf = hdr & HDR_TNF, .type_len = msg[p++]};
    if (hdr & HDR_SR) {
        if (p + 1 > len) {
            return MC_ERR_INVALID_ARG;
        }
        r.payload_len = msg[p++];
    } else {
        if (p + 4 > len) {
            return MC_ERR_INVALID_ARG;
        }
        r.payload_len = (uint32_t)msg[p] << 24 | (uint32_t)msg[p + 1] << 16 | (uint32_t)msg[p + 2] << 8 | msg[p + 3];
        p += 4;
    }
    if (hdr & HDR_IL) {
        if (p + 1 > len) {
            return MC_ERR_INVALID_ARG;
        }
        r.id_len = msg[p++];
    }
    size_t rest = len - p;
    if ((size_t)r.type_len + r.id_len > rest || r.payload_len > rest - r.type_len - r.id_len) {
        return MC_ERR_INVALID_ARG;
    }
    r.type = msg + p;
    p += r.type_len;
    r.id = msg + p;
    p += r.id_len;
    r.payload = msg + p;
    p += r.payload_len;
    *out = r;
    /* the record that ends the message ends the walk, whatever follows */
    *pos = (hdr & HDR_ME) ? len : p;
    return MC_OK;
}

int32_t mc_ndef_count(const uint8_t *msg, size_t len)
{
    size_t pos = 0;
    int32_t n = 0;
    mc_ndef_record_t r;
    mc_err_t err;
    while ((err = mc_ndef_next(msg, len, &pos, &r)) == MC_OK) {
        n++;
    }
    return err == MC_ERR_NOT_FOUND ? n : err;
}

static bool type_is(const mc_ndef_record_t *rec, const char *type)
{
    size_t n = n_len(type);
    if (rec->type_len != n) {
        return false;
    }
    for (size_t i = 0; i < n; i++) {
        uint8_t c = rec->type[i];
        if (c >= 'A' && c <= 'Z' && rec->tnf == MC_NDEF_TNF_MIME) {
            c = (uint8_t)(c - 'A' + 'a'); /* MIME types ignore case */
        }
        if (c != (uint8_t)type[i]) {
            return false;
        }
    }
    return true;
}

int32_t mc_ndef_kind(const mc_ndef_record_t *rec)
{
    if (!rec) {
        return MC_NDEF_OTHER;
    }
    switch (rec->tnf) {
    case MC_NDEF_TNF_EMPTY:
        return MC_NDEF_EMPTY;
    case MC_NDEF_TNF_WELL_KNOWN:
        return type_is(rec, "T") ? MC_NDEF_TEXT : type_is(rec, "U") ? MC_NDEF_URI : MC_NDEF_OTHER;
    case MC_NDEF_TNF_MIME:
        return type_is(rec, "text/vcard") || type_is(rec, "text/x-vcard") ? MC_NDEF_VCARD : MC_NDEF_MIME;
    default:
        return MC_NDEF_OTHER;
    }
}

/* Copies @p n bytes as a string; MC_ERR_BUF_TOO_SMALL if cut (at a UTF-8 boundary). */
static mc_err_t copy_out(char *out, size_t size, const uint8_t *s, size_t n)
{
    if (!out || size == 0) {
        return MC_ERR_BUF_TOO_SMALL;
    }
    size_t take = n < size - 1 ? n : size - 1;
    while (take < n && take > 0 && (s[take] & 0xC0) == 0x80) {
        take--; /* do not cut a character in two */
    }
    n_copy(out, s, take);
    out[take] = '\0';
    return take == n ? MC_OK : MC_ERR_BUF_TOO_SMALL;
}

mc_err_t mc_ndef_text(const mc_ndef_record_t *rec, char *lang, size_t lang_size, char *text, size_t size)
{
    if (!rec || mc_ndef_kind(rec) != MC_NDEF_TEXT || rec->payload_len < 1) {
        return MC_ERR_INVALID_ARG;
    }
    uint8_t status = rec->payload[0];
    size_t lang_len = status & 0x3F;
    if (1 + lang_len > rec->payload_len) {
        return MC_ERR_INVALID_ARG;
    }
    if (status & 0x80) {
        return MC_ERR_NOT_SUPPORTED; /* UTF-16 */
    }
    if (lang && lang_size) {
        copy_out(lang, lang_size, rec->payload + 1, lang_len);
    }
    return copy_out(text, size, rec->payload + 1 + lang_len, rec->payload_len - 1 - lang_len);
}

mc_err_t mc_ndef_uri(const mc_ndef_record_t *rec, char *out, size_t size)
{
    if (!rec || mc_ndef_kind(rec) != MC_NDEF_URI || rec->payload_len < 1 || !out || size == 0) {
        return MC_ERR_INVALID_ARG;
    }
    uint8_t code = rec->payload[0];
    const char *prefix = code < PREFIX_N ? s_prefixes[code] : "";
    size_t plen = n_len(prefix);
    if (plen >= size) {
        out[0] = '\0';
        return MC_ERR_BUF_TOO_SMALL;
    }
    n_copy(out, prefix, plen);
    return copy_out(out + plen, size - plen, rec->payload + 1, rec->payload_len - 1);
}

mc_err_t mc_ndef_vcard_get(const mc_ndef_record_t *rec, const char *key, char *out, size_t size)
{
    if (!rec || mc_ndef_kind(rec) != MC_NDEF_VCARD || !key || !*key || !out || size == 0) {
        return MC_ERR_INVALID_ARG;
    }
    out[0] = '\0';
    size_t kl = n_len(key);
    const uint8_t *s = rec->payload, *end = s + rec->payload_len;
    while (s < end) {
        const uint8_t *e = s;
        while (e < end && *e != '\n') {
            e++;
        }
        /* "TEL:..." or "TEL;TYPE=cell:..."; keys ignore case */
        bool match = (size_t)(e - s) > kl && (s[kl] == ':' || s[kl] == ';');
        for (size_t i = 0; match && i < kl; i++) {
            uint8_t c = s[i] >= 'a' && s[i] <= 'z' ? (uint8_t)(s[i] - 'a' + 'A') : s[i];
            uint8_t k = key[i] >= 'a' && key[i] <= 'z' ? (uint8_t)(key[i] - 'a' + 'A') : (uint8_t)key[i];
            match = c == k;
        }
        if (match) {
            const uint8_t *v = s + kl;
            while (v < e && *v != ':') {
                v++;
            }
            if (v < e) {
                v++;
                const uint8_t *ve = e;
                while (ve > v && (ve[-1] == '\r' || ve[-1] == ' ')) {
                    ve--;
                }
                return copy_out(out, size, v, (size_t)(ve - v));
            }
        }
        s = e < end ? e + 1 : end;
    }
    return MC_ERR_NOT_FOUND;
}

/* ---- building ---------------------------------------------------------------- */

void mc_ndef_writer_init(mc_ndef_writer_t *w, uint8_t *buf, size_t size)
{
    w->buf = buf;
    w->size = size;
    w->len = 0;
    w->last = 0;
    w->any = false;
}

/* Header and type of a record; the payload follows in a second step. */
static mc_err_t add_head(mc_ndef_writer_t *w, uint8_t tnf, const void *type, size_t type_len, size_t payload_len)
{
    if (!w || !w->buf || type_len > 255 || (type_len && !type) || payload_len > 0xFFFFFFFFu) {
        return MC_ERR_INVALID_ARG;
    }
    bool sr = payload_len < 256;
    size_t need = 2 + (sr ? 1 : 4) + type_len + payload_len;
    if (need > w->size - w->len) {
        return MC_ERR_FULL;
    }
    if (w->any) {
        w->buf[w->last] &= (uint8_t)~HDR_ME;
    }
    uint8_t *p = w->buf + w->len;
    w->last = w->len;
    *p++ = (uint8_t)((w->any ? 0 : HDR_MB) | HDR_ME | (sr ? HDR_SR : 0) | (tnf & HDR_TNF));
    *p++ = (uint8_t)type_len;
    if (sr) {
        *p++ = (uint8_t)payload_len;
    } else {
        *p++ = (uint8_t)(payload_len >> 24);
        *p++ = (uint8_t)(payload_len >> 16);
        *p++ = (uint8_t)(payload_len >> 8);
        *p++ = (uint8_t)payload_len;
    }
    n_copy(p, type, type_len);
    p += type_len;
    w->len = (size_t)(p - w->buf);
    w->any = true;
    return MC_OK;
}

static void put(mc_ndef_writer_t *w, const void *data, size_t len)
{
    n_copy(w->buf + w->len, data, len);
    w->len += len;
}

mc_err_t mc_ndef_add(mc_ndef_writer_t *w, uint8_t tnf, const void *type, size_t type_len, const void *payload,
                     size_t payload_len)
{
    if (!payload && payload_len) {
        return MC_ERR_INVALID_ARG;
    }
    mc_err_t err = add_head(w, tnf, type, type_len, payload_len);
    if (err == MC_OK) {
        put(w, payload, payload_len);
    }
    return err;
}

mc_err_t mc_ndef_add_text(mc_ndef_writer_t *w, const char *lang, const char *text)
{
    if (!text) {
        return MC_ERR_INVALID_ARG;
    }
    if (!lang || !*lang) {
        lang = "en";
    }
    size_t ll = n_len(lang), tl = n_len(text);
    if (ll > 0x3F) {
        return MC_ERR_INVALID_ARG;
    }
    mc_err_t err = add_head(w, MC_NDEF_TNF_WELL_KNOWN, "T", 1, 1 + ll + tl);
    if (err == MC_OK) {
        uint8_t status = (uint8_t)ll;
        put(w, &status, 1);
        put(w, lang, ll);
        put(w, text, tl);
    }
    return err;
}

mc_err_t mc_ndef_add_uri(mc_ndef_writer_t *w, const char *uri)
{
    if (!uri) {
        return MC_ERR_INVALID_ARG;
    }
    uint8_t code = 0;
    size_t best = 0;
    for (size_t i = 1; i < PREFIX_N; i++) {
        size_t n = n_len(s_prefixes[i]);
        if (n > best && n_starts(uri, s_prefixes[i], n)) {
            code = (uint8_t)i;
            best = n;
        }
    }
    size_t rest = n_len(uri) - best;
    mc_err_t err = add_head(w, MC_NDEF_TNF_WELL_KNOWN, "U", 1, 1 + rest);
    if (err == MC_OK) {
        put(w, &code, 1);
        put(w, uri + best, rest);
    }
    return err;
}

mc_err_t mc_ndef_add_mime(mc_ndef_writer_t *w, const char *mime, const void *data, size_t len)
{
    if (!mime) {
        return MC_ERR_INVALID_ARG;
    }
    return mc_ndef_add(w, MC_NDEF_TNF_MIME, mime, n_len(mime), data, len);
}

static bool one_line(const char *s)
{
    for (; s && *s; s++) {
        if (*s == '\r' || *s == '\n') {
            return false;
        }
    }
    return true;
}

/* The vCard is written straight into the record: its parts, in order. */
static size_t vcard_parts(const char *name, const char *phone, const char *mail, const char *parts[11])
{
    size_t n = 0;
    parts[n++] = "BEGIN:VCARD\r\nVERSION:3.0\r\nFN:";
    parts[n++] = name ? name : "";
    parts[n++] = "\r\n";
    if (phone && *phone) {
        parts[n++] = "TEL:";
        parts[n++] = phone;
        parts[n++] = "\r\n";
    }
    if (mail && *mail) {
        parts[n++] = "EMAIL:";
        parts[n++] = mail;
        parts[n++] = "\r\n";
    }
    parts[n++] = "END:VCARD\r\n";
    return n;
}

mc_err_t mc_ndef_add_vcard(mc_ndef_writer_t *w, const char *name, const char *phone, const char *mail)
{
    if (!one_line(name) || !one_line(phone) || !one_line(mail)) {
        return MC_ERR_INVALID_ARG;
    }
    const char *parts[11];
    size_t n = vcard_parts(name, phone, mail, parts), len = 0;
    for (size_t i = 0; i < n; i++) {
        len += n_len(parts[i]);
    }
    mc_err_t err = add_head(w, MC_NDEF_TNF_MIME, "text/vcard", 10, len);
    for (size_t i = 0; err == MC_OK && i < n; i++) {
        put(w, parts[i], n_len(parts[i]));
    }
    return err;
}
