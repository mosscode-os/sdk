/*
 * Mosscode SDK: API for WebAssembly apps (gate ABI 0.4). Functions marked
 * with a newer ABI than 0.1 need that version as os_min in app.json.
 *
 * Apps are freestanding C compiled to wasm32 (no libc). Every function here
 * is an import from the OS; the OS checks every pointer against the app's
 * memory and every call against the capabilities in the app's manifest.
 *
 * An app exports one function: MC_APP_MAIN { ... return MC_OK; }
 */
#ifndef MOSSCODE_H
#define MOSSCODE_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define MC_GATE_ABI_MAJOR 0
#define MC_GATE_ABI_MINOR 4

#define MC_IMPORT(name) __attribute__((import_module("env"), import_name(#name)))
#define MC_APP_MAIN __attribute__((export_name("app_main"))) int32_t app_main(void)

/* ---- errors (same values as in the OS) --------------------------------- */
typedef int32_t mc_err_t;
#define MC_OK                 0
#define MC_ERR_INVALID_ARG   -1
#define MC_ERR_INVALID_STATE -2
#define MC_ERR_NO_MEM        -3
#define MC_ERR_DENIED        -4  /* capability missing */
#define MC_ERR_QUOTA         -5
#define MC_ERR_NOT_FOUND     -6
#define MC_ERR_NOT_SUPPORTED -7  /* e.g. no display */
#define MC_ERR_BUF_TOO_SMALL -8
#define MC_ERR_FULL          -9
#define MC_ERR_IO            -10
#define MC_ERR_TIMEOUT       -11
#define MC_ERR_CRASHED       -12 /* an app ended with a trap or was stopped by force */

/* ---- user interface ------------------------------------------------------ */
typedef int32_t mc_ui_id_t;
#define MC_UI_ROOT 0
#define MC_UI_WAIT_FOREVER 0xFFFFFFFFu

#define MC_UI_TEXT      1
#define MC_UI_HEADING   2
#define MC_UI_BUTTON    3  /* sends MC_UI_EV_CLICK */
#define MC_UI_SWITCH    4  /* value 0/1, sends MC_UI_EV_CHANGE */
#define MC_UI_LIST      5
#define MC_UI_LIST_ITEM 6  /* only inside a list, sends MC_UI_EV_CLICK */
#define MC_UI_PROGRESS  7  /* value 0..100 */
#define MC_UI_SLIDER    8  /* value 0..100, sends MC_UI_EV_CHANGE */
#define MC_UI_BIG       9  /* very large text */
#define MC_UI_INPUT     10 /* text input with OS keyboard, sends MC_UI_EV_CHANGE */
#define MC_UI_PAGE      11 /* text filling the rest of the page; get_value = bytes shown;
                              set_value = text size (0 normal, 1 large; set the text again);
                              a tap sends MC_UI_EV_CLICK with value = x in percent. Gate ABI 0.4 */

#define MC_UI_INPUT_MAX_CHARS 80
#define MC_UI_INPUT_BUF (MC_UI_INPUT_MAX_CHARS * 3 + 1)

#define MC_UI_EV_CLICK      1
#define MC_UI_EV_CHANGE     2
#define MC_UI_EV_FOREGROUND 3
#define MC_UI_EV_BACKGROUND 4
#define MC_UI_EV_QUIT       5  /* return from app_main soon */

typedef struct {
    int32_t kind;
    mc_ui_id_t id;
    int32_t value;
} mc_ui_event_t;

typedef struct {
    int16_t year;
    int8_t month, day, hour, minute, second;
    int8_t weekday; /* 0 = Monday */
} mc_datetime_t;

MC_IMPORT(mc_ui_add) mc_err_t mc_ui_add(mc_ui_id_t parent, int32_t kind, const char *text, mc_ui_id_t *out_id);
MC_IMPORT(mc_ui_set_text) mc_err_t mc_ui_set_text(mc_ui_id_t id, const char *text);
MC_IMPORT(mc_ui_set_value) mc_err_t mc_ui_set_value(mc_ui_id_t id, int32_t value);
MC_IMPORT(mc_ui_get_value) mc_err_t mc_ui_get_value(mc_ui_id_t id, int32_t *out);
MC_IMPORT(mc_ui_get_text) mc_err_t mc_ui_get_text(mc_ui_id_t id, char *buf, uint32_t size);
MC_IMPORT(mc_ui_remove) mc_err_t mc_ui_remove(mc_ui_id_t id);
MC_IMPORT(mc_ui_next_event) mc_err_t mc_ui_next_event(mc_ui_event_t *ev, uint32_t timeout_ms);

/* ---- system -------------------------------------------------------------- */
MC_IMPORT(mc_log) void mc_log(const char *text);
/* Notification in the status bar. Needs NOTIFY. */
MC_IMPORT(mc_notify) mc_err_t mc_notify(const char *text);
/* Own key/value store. kv_get returns the length (>= 0) or an error (< 0). */
MC_IMPORT(mc_kv_get) int32_t mc_kv_get(const char *key, void *buf, uint32_t size);
MC_IMPORT(mc_kv_set) mc_err_t mc_kv_set(const char *key, const void *buf, uint32_t size);
MC_IMPORT(mc_time_now_ms) int64_t mc_time_now_ms(void);
MC_IMPORT(mc_time_local) mc_err_t mc_time_local(mc_datetime_t *out);

/* ---- files (gate ABI 0.4, need SD) ---------------------------------------
 * MC_FS_DATA: the app's own folder on the card (read, write; removed with the
 * app). MC_FS_BOOKS: the shared /books folder (read only). Names are plain
 * file names, up to 63 bytes. Read, size and list return a count or size
 * (>= 0) or an error (< 0).
 */
#define MC_FS_DATA  0
#define MC_FS_BOOKS 1
#define MC_FS_NAME_MAX 64

MC_IMPORT(mc_fs_read) int32_t mc_fs_read(int32_t area, const char *name, uint32_t offset, void *buf, uint32_t size);
MC_IMPORT(mc_fs_size) int32_t mc_fs_size(int32_t area, const char *name);
/* File number @p index of an area, sorted by name; MC_ERR_NOT_FOUND past the end. */
MC_IMPORT(mc_fs_list) int32_t mc_fs_list(int32_t area, uint32_t index, char *name, uint32_t name_size);
/* Replaces a file in the own folder (all or nothing). */
MC_IMPORT(mc_fs_write) mc_err_t mc_fs_write(const char *name, const void *data, uint32_t len);
MC_IMPORT(mc_fs_remove) mc_err_t mc_fs_remove(const char *name);

/* ---- small helpers (no libc) --------------------------------------------- */
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
size_t strlen(const char *s);

/* Writes the decimal number @p v to @p buf (at least 12 bytes); returns buf. */
char *mc_itoa(int32_t v, char *buf);
/* Appends @p src to @p dst (size @p size, always NUL-terminated); returns dst. */
char *mc_strlcat(char *dst, const char *src, size_t size);

#endif
