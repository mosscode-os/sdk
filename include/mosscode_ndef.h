/*
 * NDEF helpers for Mosscode apps: reading and building the records of the
 * messages that mc_nfc_ndef_read/_write/mc_nfc_emulate pass (NFC Forum
 * NDEF 1.0 without the TLV around it). Text, link (URI) and contact (vCard)
 * records; anything else through mc_ndef_add and the raw record fields.
 * Pure code in lib/mosscode_ndef.c, built into every app by build-app.sh
 * (the linker drops what an app does not use). Same names and behaviour as
 * the OS library mc_ndef.
 *
 *     uint8_t msg[MC_NFC_NDEF_MAX];
 *     int32_t n = mc_nfc_ndef_read(msg, sizeof(msg));
 *     size_t pos = 0;
 *     mc_ndef_record_t r;
 *     while (n >= 0 && mc_ndef_next(msg, (size_t)n, &pos, &r) == MC_OK) {
 *         if (mc_ndef_kind(&r) == MC_NDEF_URI) {
 *             char link[256];
 *             mc_ndef_uri(&r, link, sizeof(link));
 *         }
 *     }
 *
 *     mc_ndef_writer_t w;
 *     mc_ndef_writer_init(&w, msg, sizeof(msg));
 *     mc_ndef_add_uri(&w, "https://example.org");
 *     mc_nfc_ndef_write(msg, w.len);
 */
#ifndef MOSSCODE_NDEF_H
#define MOSSCODE_NDEF_H

#include "mosscode.h"

/* Type name formats */
#define MC_NDEF_TNF_EMPTY      0
#define MC_NDEF_TNF_WELL_KNOWN 1 /* type "T" (text), "U" (URI), ... */
#define MC_NDEF_TNF_MIME       2 /* type is a MIME type, e.g. "text/vcard" */
#define MC_NDEF_TNF_URI        3
#define MC_NDEF_TNF_EXTERNAL   4
#define MC_NDEF_TNF_UNKNOWN    5
#define MC_NDEF_TNF_UNCHANGED  6

/* Kinds of records (mc_ndef_kind) */
#define MC_NDEF_OTHER 0
#define MC_NDEF_TEXT  1 /* well-known "T" */
#define MC_NDEF_URI   2 /* well-known "U" */
#define MC_NDEF_VCARD 3 /* MIME text/vcard or text/x-vcard */
#define MC_NDEF_MIME  4 /* another MIME type */
#define MC_NDEF_EMPTY 5

typedef struct {
    uint8_t tnf;
    uint8_t type_len;
    uint8_t id_len;
    uint32_t payload_len;
    const uint8_t *type; /* point into the message */
    const uint8_t *id;
    const uint8_t *payload;
} mc_ndef_record_t;

/* ---- reading ----------------------------------------------------------------
 * Next record of @p msg from *@p pos on; advances *@p pos. Start with 0.
 * MC_ERR_NOT_FOUND after the last record, MC_ERR_INVALID_ARG for a broken
 * message, MC_ERR_NOT_SUPPORTED for chunked records. */
mc_err_t mc_ndef_next(const uint8_t *msg, size_t len, size_t *pos, mc_ndef_record_t *out);
/* Number of records, or a negative error as mc_ndef_next returns it. */
int32_t mc_ndef_count(const uint8_t *msg, size_t len);
/* MC_NDEF_TEXT, _URI, _VCARD, ... */
int32_t mc_ndef_kind(const mc_ndef_record_t *rec);
/* Text of a text record (UTF-8 only) and its language code (@p lang may be
 * NULL). MC_ERR_NOT_SUPPORTED for UTF-16; MC_ERR_BUF_TOO_SMALL cuts the text
 * between characters. */
mc_err_t mc_ndef_text(const mc_ndef_record_t *rec, char *lang, size_t lang_size, char *text, size_t size);
/* Full URI of a URI record (the prefix code expanded). */
mc_err_t mc_ndef_uri(const mc_ndef_record_t *rec, char *out, size_t size);
/* Value of the first line @p key ("FN", "TEL", "EMAIL", ...) of a vCard
 * record, parameters skipped ("TEL;TYPE=cell:..."). MC_ERR_NOT_FOUND if the
 * card has no such line. */
mc_err_t mc_ndef_vcard_get(const mc_ndef_record_t *rec, const char *key, char *out, size_t size);

/* ---- building ---------------------------------------------------------------
 * The writer appends records to @p buf; w.len is the message length to pass
 * to mc_nfc_ndef_write or mc_nfc_emulate. MC_ERR_FULL if a record does not fit
 * (the message keeps the records before it). */
typedef struct {
    uint8_t *buf;
    size_t size;
    size_t len;
    size_t last; /* offset of the last record's header */
    bool any;
} mc_ndef_writer_t;

void mc_ndef_writer_init(mc_ndef_writer_t *w, uint8_t *buf, size_t size);
/* Any record (short form below 256 bytes of payload). */
mc_err_t mc_ndef_add(mc_ndef_writer_t *w, uint8_t tnf, const void *type, size_t type_len, const void *payload,
                     size_t payload_len);
/* Text record, UTF-8, with a language code such as "de" ("en" if NULL). */
mc_err_t mc_ndef_add_text(mc_ndef_writer_t *w, const char *lang, const char *text);
/* URI record; a known prefix ("https://www." ...) is stored as its code. */
mc_err_t mc_ndef_add_uri(mc_ndef_writer_t *w, const char *uri);
mc_err_t mc_ndef_add_mime(mc_ndef_writer_t *w, const char *mime, const void *data, size_t len);
/* Contact as vCard 3.0 (MIME text/vcard) with name, phone and mail; NULL or
 * "" leaves a line out (the name line always stays). Values must not contain
 * line breaks (MC_ERR_INVALID_ARG). */
mc_err_t mc_ndef_add_vcard(mc_ndef_writer_t *w, const char *name, const char *phone, const char *mail);

#endif
