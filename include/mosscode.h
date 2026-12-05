/*
 * Mosscode SDK: API for WebAssembly apps (gate ABI 0.23). Functions marked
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
#define MC_GATE_ABI_MINOR 23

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
/* Gate ABI 0.10 (os_min "0.10"). Since 0.10 a list is a card of rows; a row's
 * text may have a smaller second line after '\n', set_value on a row shows a
 * count at its end (0 hides it). */
#define MC_UI_CARD      12 /* paper card that holds other widgets (no cards) */
#define MC_UI_BUBBLE    13 /* chat bubble: value 0 received (left), 1 own (right); text after
                              '\n' is the caption below; a tap sends MC_UI_EV_CLICK */
#define MC_UI_CHOICE    14 /* options "a|b|c", value = chosen; a tap sends MC_UI_EV_CHANGE */
#define MC_UI_CHIPS     15 /* round buttons "a|b|c"; a tap sends MC_UI_EV_CLICK, value = index */
#define MC_UI_DIVIDER   16 /* line with a small centered text */
#define MC_UI_IMAGE     17 /* picture, centered: "moos" (built in); since gate ABI 0.21 also
                              "asset:NAME" (a .mci file of the package), "file:NAME" (a .mci
                              file in the data folder, needs SD) or "" (set with mc_ui_set_image) */
#define MC_UI_QR        18 /* QR code of the text (a link to share), 240 px; set_text changes it */
#define MC_UI_TEXTAREA  19 /* text input over several lines, up to MC_UI_TEXTAREA_MAX_CHARS; the text
                              wraps, otherwise like MC_UI_INPUT. Gate ABI 0.20 */
#define MC_UI_TABS      20 /* tab bar "a|b|c", value = open tab; a tap sends MC_UI_EV_CHANGE with
                              its index, the app then shows that tab below. Gate ABI 0.21 */

#define MC_UI_INPUT_MAX_CHARS 80
#define MC_UI_INPUT_BUF (MC_UI_INPUT_MAX_CHARS * 3 + 1)
#define MC_UI_TEXTAREA_MAX_CHARS 500
#define MC_UI_TEXTAREA_BUF (MC_UI_TEXTAREA_MAX_CHARS * 3 + 1)

#define MC_UI_EV_CLICK      1
#define MC_UI_EV_CHANGE     2
#define MC_UI_EV_FOREGROUND 3
#define MC_UI_EV_BACKGROUND 4
#define MC_UI_EV_QUIT       5  /* return from app_main soon */
#define MC_UI_EV_TAP        6  /* tap on the canvas: value = x << 16 | y (gate ABI 0.12) */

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
/* Round icon at the start of a row, button or switch: an MC_ICON_* symbol or
 * up to 2 letters (initials); "" removes it. Gate ABI 0.10. */
MC_IMPORT(mc_ui_set_icon) mc_err_t mc_ui_set_icon(mc_ui_id_t id, const char *icon);

/* Pictures (gate ABI 0.21): pixels as on the canvas (2 bits each, MC_CANVAS_*,
 * the leftmost in the high bits, rows of (w + 3) / 4 bytes). A .mci file
 * (tools/mci.py makes one from PNG or PGM) is "MCI2", width and height (16 bit,
 * little endian) and the rows; large pictures are best shown by file name,
 * so they need no room in the app's memory. */
#define MC_IMAGE_MAX_W 448
#define MC_IMAGE_MAX_H 800
/* Replaces the picture of an MC_UI_IMAGE; len is the size of px. */
MC_IMPORT(mc_ui_set_image) mc_err_t mc_ui_set_image(mc_ui_id_t id, int32_t w, int32_t h, const void *px,
                                                    uint32_t len);

/* Symbols for mc_ui_set_icon (the launcher icon is a name in app.json). */
#define MC_ICON_SETTINGS "\xEF\x80\x93"
#define MC_ICON_HOME     "\xEF\x80\x95"
#define MC_ICON_LIST     "\xEF\x80\x8B"
#define MC_ICON_BELL     "\xEF\x83\xB3"
#define MC_ICON_EDIT     "\xEF\x8C\x84"
#define MC_ICON_FILE     "\xEF\x85\x9B"
#define MC_ICON_REFRESH  "\xEF\x80\xA1"
#define MC_ICON_CHECK    "\xEF\x80\x8C"
#define MC_ICON_CLOCK    "\xEF\x80\x97"
#define MC_ICON_BOOK     "\xEF\x80\xAD"
#define MC_ICON_TOWER    "\xEF\x94\x99"
#define MC_ICON_COMMENT  "\xEF\x81\xB5"
#define MC_ICON_USER     "\xEF\x80\x87"
#define MC_ICON_HASHTAG  "\xEF\x8A\x92"
#define MC_ICON_SEARCH   "\xEF\x80\x82"
#define MC_ICON_SEEDLING "\xEF\x93\x98"
#define MC_ICON_STAR     "\xEF\x80\x85"
#define MC_ICON_TRASH    "\xEF\x8B\xAD"

/* ---- system -------------------------------------------------------------- */
MC_IMPORT(mc_log) void mc_log(const char *text);
/* Notification in the status bar. Needs NOTIFY. */
MC_IMPORT(mc_notify) mc_err_t mc_notify(const char *text);
/* Own key/value store. kv_get returns the length (>= 0) or an error (< 0). */
MC_IMPORT(mc_kv_get) int32_t mc_kv_get(const char *key, void *buf, uint32_t size);
MC_IMPORT(mc_kv_set) mc_err_t mc_kv_set(const char *key, const void *buf, uint32_t size);
MC_IMPORT(mc_time_now_ms) int64_t mc_time_now_ms(void);
MC_IMPORT(mc_time_local) mc_err_t mc_time_local(mc_datetime_t *out);
/* Local date and time of @p epoch (seconds since 1970, UTC). Gate ABI 0.21. */
MC_IMPORT(mc_time_from_epoch) mc_err_t mc_time_from_epoch(uint32_t epoch, mc_datetime_t *out);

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
/* Replaces a file in the own folder (all or nothing). Since OS 0.37 all files
 * of the folder together may hold "data_kib" of app.json (default 65536 =
 * 64 MiB); past that the write fails with MC_ERR_QUOTA. */
MC_IMPORT(mc_fs_write) mc_err_t mc_fs_write(const char *name, const void *data, uint32_t len);
MC_IMPORT(mc_fs_remove) mc_err_t mc_fs_remove(const char *name);

/* ---- gate ABI 0.8 ---------------------------------------------------------
 * Everything below needs os_min "0.8". The structs are copied as they are;
 * their sizes are fixed (checked at the end of this file).
 */

/* Frontlight: on/off and brightness 1..100 %. Needs FRONTLIGHT.
 * frontlight_get fills two int32: on (0/1) and brightness. */
MC_IMPORT(mc_frontlight_set) mc_err_t mc_frontlight_set(int32_t on, int32_t level);
MC_IMPORT(mc_frontlight_get) mc_err_t mc_frontlight_get(int32_t out[2]);

/* Rebuilds the whole E-paper (flickers, removes ghosting). Needs EPD_REFRESH. */
MC_IMPORT(mc_display_full_refresh) mc_err_t mc_display_full_refresh(void);

typedef struct {
    char os_version[16];
    uint16_t abi_major;
    uint16_t abi_minor;
    uint32_t uptime_s;
    uint32_t apps_registered;
    uint32_t apps_running;
    uint32_t notifications;
} mc_sysinfo_t;

/* Needs SYSTEM. */
MC_IMPORT(mc_sysinfo) mc_err_t mc_sysinfo(mc_sysinfo_t *out);

typedef struct {
    int16_t battery_percent; /* 0..100, -1 unknown */
    int16_t battery_mv;      /* -1 unknown */
    int8_t charging;         /* 1, 0, -1 unknown */
    uint32_t idle_s;         /* standby after this many seconds without touch, 0 = never */
} mc_power_info_t;

/* Battery and standby; needs no capability. */
MC_IMPORT(mc_power_info) mc_err_t mc_power_info(mc_power_info_t *out);

/* ---- alarms and timer (need NOTIFY) --------------------------------------
 * Four alarms, shared by all apps (the clock app shows them), and one
 * countdown. When one is due, the OS rings and shows a notice. */
#define MC_ALARM_MAX 4
#define MC_ALARM_DAILY 0x7F /* days: bit 0 = Monday .. bit 6 = Sunday */
#define MC_ALARM_ONCE 0     /* no day: rings at the next occurrence, then switches itself off (OS 0.34) */

typedef struct {
    bool used;
    bool on;
    uint8_t hour, minute;
    uint8_t days; /* bit 0 = Monday ... bit 6 = Sunday; 0 = once (before OS 0.34: never) */
} mc_alarm_t;

MC_IMPORT(mc_alarm_get) mc_err_t mc_alarm_get(int32_t index, mc_alarm_t *out);
/* used = false deletes the alarm. */
MC_IMPORT(mc_alarm_set) mc_err_t mc_alarm_set(int32_t index, const mc_alarm_t *alarm);
/* Countdown of 1 s .. 24 h; replaces a running one. */
MC_IMPORT(mc_timer_start) mc_err_t mc_timer_start(uint32_t seconds);
MC_IMPORT(mc_timer_stop) mc_err_t mc_timer_stop(void);
/* Seconds left (>= 0, 0 if none runs) or an error (< 0). */
MC_IMPORT(mc_timer_left) int32_t mc_timer_left(void);

/* ---- mesh: MeshCore over LoRa ---------------------------------------------
 * The OS runs one MeshCore node; apps share it. Reading needs LORA_RX;
 * sending, the node's name, adverts, channels and forgetting contacts need
 * LORA_TX. Contacts are named by the first 6 bytes of their public key.
 * Channel slot 0 is the public channel, 1..3 are own channels. */
#define MC_MESH_KEY_LEN 6
#define MC_MESH_TEXT_MAX 160 /* bytes */
#define MC_MESH_CHANNELS 4
#define MC_MESH_DIRECT 0xFF  /* mc_mesh_message_t.channel of a direct message */
#define MC_MESH_GONE 0xFE    /* ... of a message on a removed channel */

#define MC_MESH_IN        0  /* received */
#define MC_MESH_SENT      1  /* sent, no confirmation yet */
#define MC_MESH_DELIVERED 2  /* the recipient confirmed it */
#define MC_MESH_FAILED    3  /* no confirmation in time */

typedef struct {
    bool ready;              /* radio and mesh run */
    char name[32];           /* this node */
    uint8_t key[MC_MESH_KEY_LEN];
    uint32_t contacts;
    uint32_t messages;
    uint32_t newest;         /* seq of the newest message, 0 if none: poll it */
} mc_mesh_info_t;

typedef struct {
    char name[32];
    uint8_t key[MC_MESH_KEY_LEN];
    uint8_t type;            /* 1 chat, 2 repeater, 3 room, 4 sensor */
    uint8_t hops;            /* 0xFF: path unknown */
    uint32_t heard;          /* their clock, seconds since 1970 */
} mc_mesh_contact_t;

typedef struct {
    uint32_t seq;            /* grows with every message */
    uint32_t time;           /* seconds since 1970 */
    uint8_t channel;         /* channel slot, or MC_MESH_DIRECT */
    uint8_t key[MC_MESH_KEY_LEN]; /* contact of a direct message */
    char peer[32];           /* contact, or the sender on a channel */
    uint8_t state;           /* MC_MESH_IN ... MC_MESH_FAILED */
    char text[MC_MESH_TEXT_MAX + 1];
} mc_mesh_message_t;

typedef struct {
    char name[32];
    char psk[48];            /* key to share, base64 */
} mc_mesh_channel_t;

MC_IMPORT(mc_mesh_info) mc_err_t mc_mesh_info(mc_mesh_info_t *out);
MC_IMPORT(mc_mesh_contact) mc_err_t mc_mesh_contact(uint32_t index, mc_mesh_contact_t *out);
/* Message @p index, 0 = newest (the OS keeps the last 40). */
MC_IMPORT(mc_mesh_message) mc_err_t mc_mesh_message(uint32_t index, mc_mesh_message_t *out);
/* MC_ERR_NOT_FOUND for a free slot. */
MC_IMPORT(mc_mesh_channel) mc_err_t mc_mesh_channel(uint32_t slot, mc_mesh_channel_t *out);
MC_IMPORT(mc_mesh_send) mc_err_t mc_mesh_send(const uint8_t key[MC_MESH_KEY_LEN], const char *text);
MC_IMPORT(mc_mesh_send_channel) mc_err_t mc_mesh_send_channel(uint32_t slot, const char *text);
/* Announces the node to everyone in reach. */
MC_IMPORT(mc_mesh_advert) mc_err_t mc_mesh_advert(void);
MC_IMPORT(mc_mesh_set_name) mc_err_t mc_mesh_set_name(const char *name);
/* Forgets a contact; it comes back with its next advert. */
MC_IMPORT(mc_mesh_contact_remove) mc_err_t mc_mesh_contact_remove(const uint8_t key[MC_MESH_KEY_LEN]);
/* @p psk "" for none: "#name" is the hashtag channel every MeshCore app finds
 * under that name, any other name a new private channel with a random key.
 * A channel with the same key returns its slot. @p slot may be NULL. */
MC_IMPORT(mc_mesh_channel_add) mc_err_t mc_mesh_channel_add(const char *name, const char *psk, uint32_t *slot);
/* Not the public channel (slot 0). */
MC_IMPORT(mc_mesh_channel_remove) mc_err_t mc_mesh_channel_remove(uint32_t slot);

/* ---- radio settings (reading needs no capability) ------------------------ */
typedef struct {
    uint32_t freq_khz;       /* e.g. 869618 */
    uint16_t bw_x10;         /* bandwidth in 0.1 kHz, e.g. 625 = 62.5 kHz */
    uint8_t sf;              /* spreading factor 7..12 */
    uint8_t cr;              /* coding rate 5..8 for 4/5..4/8 */
    int8_t tx_dbm;
    bool ready;              /* the radio runs */
    uint32_t rx, tx;         /* packets since boot */
    int16_t last_rssi;       /* dBm of the last packet */
    int8_t last_snr;         /* dB */
    bool managed;            /* another app sets the radio (Meshtastic, gate ABI 0.18): only it can change it */
} mc_radio_t;

MC_IMPORT(mc_radio_get) mc_err_t mc_radio_get(mc_radio_t *out);

/* ---- gate ABI 0.12 --------------------------------------------------------
 * Files of the package: read only, no capability. The files an app brings
 * in assets/ of its .spore (or the folder assets/ of an unpacked app in
 * developer mode), by plain file name. Read returns the bytes read, size the
 * file size (>= 0), or an error (< 0); MC_ERR_NOT_FOUND for unknown names.
 */
MC_IMPORT(mc_asset_read) int32_t mc_asset_read(const char *name, uint32_t offset, void *buf, uint32_t size);
MC_IMPORT(mc_asset_size) int32_t mc_asset_size(const char *name);

/*
 * Canvas: needs CANVAS. Instead of its widget page the app shows a picture of
 * its own on the whole screen (MC_CANVAS_W x MC_CANVAS_H, portrait), in four
 * levels, without the status bar. A tap sends MC_UI_EV_TAP; a long press
 * always leads back to the home screen like the pill in the status bar.
 * Drawing changes the canvas; the screen follows with mc_canvas_flush (the OS
 * picks the refresh: a large change gets a full refresh with clean greys,
 * small ones are fast and show grey as a dot pattern until the next full
 * one). In standby a shown canvas stays on the screen.
 */
#define MC_CANVAS_W 480
#define MC_CANVAS_H 800
#define MC_CANVAS_BLACK 0
#define MC_CANVAS_DARK  1
#define MC_CANVAS_LIGHT 2
#define MC_CANVAS_WHITE 3

/* on = 1 shows the canvas, 0 the widget page again. The canvas starts white. */
MC_IMPORT(mc_canvas_show) mc_err_t mc_canvas_show(int32_t on);
/* Copies w x h pixels to x/y: 2 bits each (MC_CANVAS_*), the leftmost in the
 * high bits, every row starting on a new byte ((w + 3) / 4 bytes); len is the
 * size of px. Parts outside the canvas are cut off. */
MC_IMPORT(mc_canvas_draw) mc_err_t mc_canvas_draw(int32_t x, int32_t y, int32_t w, int32_t h, const void *px,
                                                  uint32_t len);
/* Fills a rectangle with one level. */
MC_IMPORT(mc_canvas_fill) mc_err_t mc_canvas_fill(int32_t x, int32_t y, int32_t w, int32_t h, uint32_t level);
/* Shows what was drawn since the last flush. */
MC_IMPORT(mc_canvas_flush) mc_err_t mc_canvas_flush(void);

/* ---- gate ABI 0.14: languages ---------------------------------------------
 * Free. German and English are built into the OS, more languages come as
 * language packs from the store. An app brings its texts in
 * assets/strings.txt, one section per language:
 *
 *     [de]
 *     title=Zähler
 *     count={1} Klicks
 *     [en]
 *     title=Counter
 *     count={1} clicks
 *
 * Escapes \n and \\; placeholders {1} .. {9} (no printf formats), the same
 * in every language (spore pack checks it). mc_text looks a key up in the
 * language pack's section for this app, then in strings.txt in the active
 * language, English, German. Not found: the key itself and MC_ERR_NOT_FOUND.
 * Both return the length (>= 0) or an error. When the language changes, the
 * OS ends the app (MC_UI_EV_QUIT) and starts it again. Names and
 * descriptions in other languages go into app.json:
 *     "i18n": {"en": {"name": "Counter", "description": "..."}}
 */
MC_IMPORT(mc_lang_get) int32_t mc_lang_get(char *buf, uint32_t size);
MC_IMPORT(mc_text) int32_t mc_text(const char *key, char *buf, uint32_t size);

/* ---- gate ABI 0.19: NFC (needs NFC) ----------------------------------------
 * The device reads and writes NFC tags and can itself act as a tag (an
 * NTAG215 that a phone reads). mc_nfc_scan waits up to timeout_ms (at most
 * 5000) for a tag and keeps it as the app's current tag; the other calls work
 * on it: MC_ERR_INVALID_STATE without one, MC_ERR_IO if it left the field,
 * MC_ERR_NOT_FOUND from mc_nfc_scan if none came. Calls block while the
 * reader talks to the tag.
 *
 * NDEF messages are the plain record sequence (NFC Forum NDEF 1.0) without
 * the TLV a tag stores around it, e.g. a URI record "https://example.org":
 *     D1 01 0C 55 04 'e' 'x' 'a' 'm' 'p' 'l' 'e' '.' 'o' 'r' 'g'
 * (header MB|ME|SR|well-known, type length 1, payload length 12, type 'U',
 * prefix code 4 = "https://", the rest of the link). Reading returns the
 * length (>= 0) or an error; MC_ERR_BUF_TOO_SMALL if the message is larger.
 *
 * Blocks: block_size bytes each (4 on NTAG/Ultralight and most ISO 15693
 * tags, 16 on MIFARE Classic). Writing refuses blocks that could lock or
 * break the tag (UID, lock and configuration pages, sector trailers) with
 * MC_ERR_INVALID_ARG. MIFARE Classic needs a key: pass NULL for key A
 * FF FF FF FF FF FF; a wrong key gives MC_ERR_DENIED.
 *
 * Emulation lasts until mc_nfc_emulate_stop or the end of the app; nobody
 * can read tags meanwhile (MC_ERR_INVALID_STATE). */
#define MC_NFC_NDEF_MAX 1024 /* largest message to read or write */
#define MC_NFC_EMU_MAX 491   /* largest message of the emulated tag */
#define MC_NFC_BLOCK_MAX 32

#define MC_NFC_TECH_A 1 /* ISO 14443 A */
#define MC_NFC_TECH_B 2
#define MC_NFC_TECH_F 3 /* FeliCa */
#define MC_NFC_TECH_V 4 /* ISO 15693 */

#define MC_NFC_FAMILY_OTHER      0
#define MC_NFC_FAMILY_ULTRALIGHT 1 /* NTAG21x, MIFARE Ultralight */
#define MC_NFC_FAMILY_CLASSIC    2 /* MIFARE Classic */
#define MC_NFC_FAMILY_ISO_DEP    3 /* DESFire, ST25TA, ... */
#define MC_NFC_FAMILY_VICINITY   4 /* ISO 15693: ICODE, ST25DV */
#define MC_NFC_FAMILY_FELICA     5

typedef struct {
    uint8_t tech;        /* MC_NFC_TECH_* */
    uint8_t family;      /* MC_NFC_FAMILY_* */
    uint8_t uid_len;
    uint8_t sak;         /* NFC-A */
    uint8_t uid[10];
    uint16_t atqa;       /* NFC-A */
    uint16_t block_size; /* 0: no block access */
    uint16_t blocks;
    uint16_t user_bytes; /* user memory, roughly the room for NDEF */
    uint16_t reserved;
    char name[24];       /* "NTAG215", "MIFARE Classic 1K", ... */
} mc_nfc_tag_t;

typedef struct {
    uint8_t key[6];
    uint8_t key_b; /* 1: key B */
    uint8_t reserved;
} mc_nfc_key_t;

typedef struct {
    uint8_t ready;      /* the device has NFC */
    uint8_t emu_state;  /* 0 off, 1 waiting for a reader, 2 a reader is reading */
    uint8_t emu_mine;   /* this app emulates */
    uint8_t reserved;
    uint32_t emu_reads; /* readers since the emulation started */
} mc_nfc_status_t;

MC_IMPORT(mc_nfc_status) mc_err_t mc_nfc_status(mc_nfc_status_t *out);
MC_IMPORT(mc_nfc_scan) mc_err_t mc_nfc_scan(uint32_t timeout_ms, mc_nfc_tag_t *out);
MC_IMPORT(mc_nfc_ndef_read) int32_t mc_nfc_ndef_read(uint8_t *buf, uint32_t size);
MC_IMPORT(mc_nfc_ndef_write) mc_err_t mc_nfc_ndef_write(const uint8_t *msg, uint32_t len);
MC_IMPORT(mc_nfc_block_read) int32_t mc_nfc_block_read(uint32_t block, const mc_nfc_key_t *key, uint8_t *buf,
                                                       uint32_t size);
MC_IMPORT(mc_nfc_block_write) mc_err_t mc_nfc_block_write(uint32_t block, const mc_nfc_key_t *key,
                                                          const uint8_t *data, uint32_t len);
MC_IMPORT(mc_nfc_emulate) mc_err_t mc_nfc_emulate(const uint8_t *ndef, uint32_t len);
MC_IMPORT(mc_nfc_emulate_stop) mc_err_t mc_nfc_emulate_stop(void);

/* ---- gate ABI 0.21: mesh details ------------------------------------------
 * More of the MeshCore node (see "mesh" above); everything here needs
 * os_min "0.21". Reading and marking as read need LORA_RX; everything else
 * LORA_TX. A chat is a channel slot, or MC_MESH_DIRECT with a contact key;
 * for a channel the key may be NULL. */
#define MC_MESH_ATTEMPTS 3        /* sends of a direct message, the last one by flood */
#define MC_MESH_BLOCKED_MAX 8
#define MC_MESH_MSGF_UNREAD  0x01 /* received and not yet read */
#define MC_MESH_MSGF_MENTION 0x02 /* names this node: "@[name]" */
#define MC_MESH_MSGF_CLI     0x04 /* a command to a repeater or room, or its reply */
#define MC_MESH_MSGF_ROOM    0x08 /* a post in a room (key: the room), peer: its author */
#define MC_MESH_CF_FAVOURITE 0x01 /* contact flags */
#define MC_MESH_CF_MUTED     0x80

typedef struct {
    mc_mesh_message_t m;
    uint8_t hops;            /* received: hops it travelled, 0xFF unknown */
    int8_t snr_x4;           /* received: SNR in 1/4 dB */
    uint8_t repeats;         /* own channel message: times heard repeated */
    uint8_t attempt;         /* own direct message: sends so far */
    uint8_t flags;           /* MC_MESH_MSGF_* */
} mc_mesh_message_ex_t;

typedef struct {
    char name[32];
    uint8_t pub[32];         /* full public key */
    uint8_t type;            /* 1 chat, 2 repeater, 3 room, 4 sensor */
    uint8_t flags;           /* MC_MESH_CF_* */
    uint8_t path_len;        /* hops of the known path, 0xFF unknown */
    uint8_t hash_size;       /* bytes per hop in path */
    uint8_t path[64];
    int32_t lat_e6, lon_e6;  /* position from its advert, 0/0 none */
    uint32_t advert_time;    /* their clock */
    uint32_t heard;          /* our clock: last advert or path update, 0 unknown */
} mc_mesh_contact_info_t;

#define MC_MESH_NOTIFY_ALL      0
#define MC_MESH_NOTIFY_MENTIONS 1
#define MC_MESH_NOTIFY_NONE     2
#define MC_MESH_SCOPE_MAX 32     /* region name incl. NUL */

typedef struct {
    uint8_t notify;          /* MC_MESH_NOTIFY_* */
    uint8_t keep_days;       /* messages older than this are deleted, 0 = kept */
    char scope[MC_MESH_SCOPE_MAX]; /* flood scope: "" = the node's (prefs.scope), "*" = none,
                                      else this region (letters, digits, - _ .) */
} mc_mesh_channel_prefs_t;

typedef struct {
    bool notify_new_contacts; /* notification when a node is heard for the first time */
    bool share_position;      /* adverts carry the position below */
    int32_t lat_e6, lon_e6;   /* own position in millionths of a degree, 0/0 none */
    uint16_t advert_hours;    /* announce the node every so many hours, 0 = only by hand */
    char scope[MC_MESH_SCOPE_MAX]; /* flood scope (region), "" none; letters, digits, - _ . */
} mc_mesh_prefs_t;

MC_IMPORT(mc_mesh_message_ex) mc_err_t mc_mesh_message_ex(uint32_t index, mc_mesh_message_ex_t *out);
MC_IMPORT(mc_mesh_mark_read) mc_err_t mc_mesh_mark_read(uint32_t channel, const uint8_t key[MC_MESH_KEY_LEN]);
MC_IMPORT(mc_mesh_message_delete) mc_err_t mc_mesh_message_delete(uint32_t seq);
/* Deletes the messages of a chat; MC_MESH_GONE: of all removed channels. */
MC_IMPORT(mc_mesh_chat_clear) mc_err_t mc_mesh_chat_clear(uint32_t channel, const uint8_t key[MC_MESH_KEY_LEN]);
/* Sends an own message again: a direct one with a new attempt (by flood
 * after a failure), a channel message as the same packet. */
MC_IMPORT(mc_mesh_resend) mc_err_t mc_mesh_resend(uint32_t seq);
MC_IMPORT(mc_mesh_contact_info) mc_err_t mc_mesh_contact_info(const uint8_t key[MC_MESH_KEY_LEN],
                                                              mc_mesh_contact_info_t *out);
/* Sets favourite and muted; other flags stay. */
MC_IMPORT(mc_mesh_contact_set_flags) mc_err_t mc_mesh_contact_set_flags(const uint8_t key[MC_MESH_KEY_LEN],
                                                                        uint32_t flags);
/* Forgets the path: the next message goes by flood and finds a new one. */
MC_IMPORT(mc_mesh_reset_path) mc_err_t mc_mesh_reset_path(const uint8_t key[MC_MESH_KEY_LEN]);
/* Not the public channel (slot 0). */
MC_IMPORT(mc_mesh_channel_rename) mc_err_t mc_mesh_channel_rename(uint32_t slot, const char *name);
MC_IMPORT(mc_mesh_channel_prefs) mc_err_t mc_mesh_channel_prefs(uint32_t slot, mc_mesh_channel_prefs_t *out);
MC_IMPORT(mc_mesh_channel_set_prefs) mc_err_t mc_mesh_channel_set_prefs(uint32_t slot,
                                                                        const mc_mesh_channel_prefs_t *prefs);
/* Channel senders whose messages are dropped, by name (blocked 1, or 0 to
 * unblock). MC_ERR_FULL past MC_MESH_BLOCKED_MAX. */
MC_IMPORT(mc_mesh_block) mc_err_t mc_mesh_block(const char *name, int32_t blocked);
/* Blocked name @p index; MC_ERR_NOT_FOUND past the end. */
MC_IMPORT(mc_mesh_blocked) mc_err_t mc_mesh_blocked(uint32_t index, char name[32]);
MC_IMPORT(mc_mesh_prefs) mc_err_t mc_mesh_prefs(mc_mesh_prefs_t *out);
MC_IMPORT(mc_mesh_set_prefs) mc_err_t mc_mesh_set_prefs(const mc_mesh_prefs_t *prefs);
/* Announces the node only to direct neighbours (zero hop). */
MC_IMPORT(mc_mesh_advert_local) mc_err_t mc_mesh_advert_local(void);
/* The node's full public key, to share it. */
MC_IMPORT(mc_mesh_self_pub) mc_err_t mc_mesh_self_pub(uint8_t out[32]);

/* ---- gate ABI 0.21: mesh tools --------------------------------------------
 * Adding a contact, setting a path, ping and trace need LORA_TX, the result
 * LORA_RX. One ping or trace at a time: a new one replaces the last; poll
 * mc_mesh_probe until it is no longer MC_MESH_PROBE_WAITING. */
#define MC_MESH_PROBE_HOPS 16

#define MC_MESH_PROBE_NONE  0
#define MC_MESH_PROBE_PING  1    /* a request by flood: finds the path, answers with the battery */
#define MC_MESH_PROBE_TRACE 2    /* along the known path and back: the SNR at every hop */

#define MC_MESH_PROBE_IDLE      0
#define MC_MESH_PROBE_WAITING   1
#define MC_MESH_PROBE_DONE      2
#define MC_MESH_PROBE_NO_ANSWER 3

typedef struct {
    uint8_t kind;            /* MC_MESH_PROBE_NONE ... MC_MESH_PROBE_TRACE */
    uint8_t state;           /* MC_MESH_PROBE_IDLE ... MC_MESH_PROBE_NO_ANSWER */
    uint8_t key[MC_MESH_KEY_LEN];
    uint32_t rtt_ms;         /* there and back */
    uint8_t out_hops;        /* ping: hops to the contact */
    uint8_t back_hops;       /* ping: hops of the answer */
    uint8_t n;               /* hops in hash[] (trace: there and back) */
    uint8_t hash[MC_MESH_PROBE_HOPS]; /* first byte of each repeater's key */
    int8_t snr_x4[MC_MESH_PROBE_HOPS + 1]; /* trace: SNR at each hop, the last one here (1/4 dB) */
    uint16_t battery_mv;     /* ping: the contact's battery, 0 unknown */
} mc_mesh_probe_t;

/* Adds a contact by its full public key (from a link or QR code), or renames
 * a known one. @p type 1 chat, 2 repeater, 3 room, 4 sensor. */
MC_IMPORT(mc_mesh_contact_add) mc_err_t mc_mesh_contact_add(const uint8_t pub[32], const char *name, uint32_t type);
/* Sets the path by hand: @p n one-byte repeater hashes (at most
 * MC_MESH_PROBE_HOPS), 0 = direct neighbour (@p hashes may then be NULL). */
MC_IMPORT(mc_mesh_set_path) mc_err_t mc_mesh_set_path(const uint8_t key[MC_MESH_KEY_LEN], const uint8_t *hashes,
                                                      uint32_t n);
MC_IMPORT(mc_mesh_ping) mc_err_t mc_mesh_ping(const uint8_t key[MC_MESH_KEY_LEN]);
/* Needs a known path of one-byte hashes with at least one repeater
 * (MC_ERR_INVALID_STATE otherwise). */
MC_IMPORT(mc_mesh_trace) mc_err_t mc_mesh_trace(const uint8_t key[MC_MESH_KEY_LEN]);
MC_IMPORT(mc_mesh_probe) mc_err_t mc_mesh_probe(mc_mesh_probe_t *out);

/* ---- gate ABI 0.21: mesh servers ------------------------------------------
 * Repeaters, rooms and sensors. Login, requests and commands need LORA_TX,
 * their result LORA_RX. One login or request at a time: a new one replaces
 * the last; poll mc_mesh_remote until it is no longer
 * MC_MESH_REMOTE_WAITING. Export and import need LORA_TX and SD and use
 * MC_MESH_EXPORT_FILE in the app's data folder (MC_FS_DATA). */
#define MC_MESH_READINGS_MAX 12
#define MC_MESH_PASSWORD_MAX 15
#define MC_MESH_PEERS_MAX 24
#define MC_MESH_EXPORT_FILE "meshcore-export.json"

#define MC_MESH_REMOTE_NONE       0
#define MC_MESH_REMOTE_LOGIN      1
#define MC_MESH_REMOTE_STATUS     2 /* statistics of a repeater or room */
#define MC_MESH_REMOTE_TELEMETRY  3 /* sensors as Cayenne LPP */
#define MC_MESH_REMOTE_REGIONS    4 /* regions a repeater passes floods for; needs a known path */
#define MC_MESH_REMOTE_ACCESS     5 /* access list of a repeater or room (admins only) */
#define MC_MESH_REMOTE_NEIGHBOURS 6 /* repeaters a repeater hears directly, newest first */

#define MC_MESH_REMOTE_IDLE      0
#define MC_MESH_REMOTE_WAITING   1
#define MC_MESH_REMOTE_DONE      2
#define MC_MESH_REMOTE_DENIED    3 /* login refused */
#define MC_MESH_REMOTE_NO_ANSWER 4 /* also a wrong password: servers stay silent */

/* A telemetry value as Cayenne LPP encodes it (raw integers, sign-extended):
 * 103 temperature 0.1 °C, 104 humidity 0.5 %, 115 pressure 0.1 hPa,
 * 116 voltage 0.01 V, 117 current 0.001 A, 136 GPS lat, lon 0.0001°, alt 0.01 m ... */
typedef struct {
    uint8_t channel;         /* 1 = the node itself */
    uint8_t type;
    uint8_t n;               /* values in v[] */
    int32_t v[3];
} mc_mesh_reading_t;

typedef struct {
    uint16_t battery_mv;
    uint16_t tx_queue;
    int16_t noise_floor;     /* dBm */
    int16_t last_rssi;       /* dBm */
    int16_t last_snr_x4;
    uint16_t err_events;
    uint32_t packets_recv, packets_sent;
    uint32_t air_secs;       /* time spent sending */
    uint32_t uptime_secs;
    uint32_t sent_flood, sent_direct, recv_flood, recv_direct;
    uint16_t direct_dups, flood_dups;
    uint32_t rx_air_secs;    /* repeater: time spent receiving */
    uint32_t recv_errors;    /* repeater */
    uint16_t posted, pushed; /* room: posts stored, posts delivered */
} mc_mesh_status_t;

/* An entry of an access list or a neighbour list. */
typedef struct {
    uint8_t key[MC_MESH_KEY_LEN]; /* first bytes of its public key */
    uint8_t permissions;     /* access list: 1 read only, 2 read/write, 3 admin */
    int8_t snr_x4;           /* neighbours: SNR it was last heard with, 1/4 dB */
    uint32_t heard_secs;     /* neighbours: seconds since it was last heard */
} mc_mesh_peer_t;

typedef struct {
    uint8_t kind;            /* MC_MESH_REMOTE_NONE ... MC_MESH_REMOTE_NEIGHBOURS */
    uint8_t state;           /* MC_MESH_REMOTE_IDLE ... MC_MESH_REMOTE_NO_ANSWER */
    uint8_t key[MC_MESH_KEY_LEN];
    uint32_t rtt_ms;
    bool admin;              /* login */
    uint8_t permissions;     /* login: 0 guest, 1 read only, 2 read/write, 3 admin */
    uint8_t fw_level;
    uint32_t their_time;     /* their clock in the answer, 0 unknown */
    mc_mesh_status_t status;
    uint8_t n;               /* telemetry: values in readings[] */
    mc_mesh_reading_t readings[MC_MESH_READINGS_MAX];
    char text[MC_MESH_TEXT_MAX + 1]; /* regions, separated by commas ("*": also unscoped) */
    uint16_t total;          /* neighbours the repeater knows (may be more than came) */
    uint8_t n_peers;         /* access list, neighbours: entries in peers[] */
    mc_mesh_peer_t peers[MC_MESH_PEERS_MAX];
} mc_mesh_remote_t;

typedef struct {
    bool admin;
    uint8_t permissions;
    uint32_t since;          /* seconds since 1970, 0 unknown */
} mc_mesh_session_t;

typedef struct {
    bool identity;           /* the private key was taken over */
    uint16_t contacts;       /* added or updated */
    uint16_t channels;       /* added */
    uint16_t skipped;        /* no room left */
} mc_mesh_import_t;

/* Logs in to a repeater, room or sensor; @p password "" for a guest. A room
 * then sends its posts since the last one (MC_MESH_MSGF_ROOM). */
MC_IMPORT(mc_mesh_login) mc_err_t mc_mesh_login(const uint8_t key[MC_MESH_KEY_LEN], const char *password);
MC_IMPORT(mc_mesh_logout) mc_err_t mc_mesh_logout(const uint8_t key[MC_MESH_KEY_LEN]);
/* MC_ERR_NOT_FOUND if not logged in. */
MC_IMPORT(mc_mesh_session) mc_err_t mc_mesh_session(const uint8_t key[MC_MESH_KEY_LEN], mc_mesh_session_t *out);
/* Status, telemetry, regions, access list or neighbours (MC_MESH_REMOTE_STATUS
 * ... MC_MESH_REMOTE_NEIGHBOURS). */
MC_IMPORT(mc_mesh_request) mc_err_t mc_mesh_request(const uint8_t key[MC_MESH_KEY_LEN], uint32_t kind);
MC_IMPORT(mc_mesh_remote) mc_err_t mc_mesh_remote(mc_mesh_remote_t *out);
/* A command line for a repeater or room (admins); command and reply land in
 * the messages with MC_MESH_MSGF_CLI. */
MC_IMPORT(mc_mesh_command) mc_err_t mc_mesh_command(const uint8_t key[MC_MESH_KEY_LEN], const char *text);
/* Writes identity (with the private key!) and configuration to the export
 * file; import reads it back, merging contacts and channels. The file may also
 * hold only a private key as 128 hex digits (as the MeshCore app exports it). */
MC_IMPORT(mc_mesh_export) mc_err_t mc_mesh_export(void);
MC_IMPORT(mc_mesh_import) mc_err_t mc_mesh_import(mc_mesh_import_t *out);

/* ---- gate ABI 0.22 --------------------------------------------------------
 * os_min "0.22". Settings and store apps in WebAssembly: the calls need
 * SYSTEM (time, power, radio, developer mode, language, keyboard, display) or
 * INSTALL (store), as for the built-in apps; reading languages, layouts and
 * the display is free.
 */

/* Plural forms: KEY.one and KEY.other in strings.txt (German and English need
 * no more); a language pack may add KEY.zero, KEY.two, KEY.few and KEY.many
 * where its language needs them (Polish: 2 few, 5 many). Looks up KEY.<form
 * of n> and falls back to KEY.other; returns the length or an error. Free. */
MC_IMPORT(mc_text_n) int32_t mc_text_n(const char *key, uint32_t n, char *buf, uint32_t size);

/* Data folder: KiB used and the quota ("data_kib" in app.json). Needs SD. */
typedef struct {
    uint32_t used_kib;
    uint32_t quota_kib;
} mc_fs_usage_t;
MC_IMPORT(mc_fs_usage) mc_err_t mc_fs_usage(mc_fs_usage_t *out);

/* Sets the local time; the weekday is computed, the device keeps it in its
 * RTC. MC_ERR_INVALID_ARG for impossible dates or years outside 2025..2099. */
MC_IMPORT(mc_time_set) mc_err_t mc_time_set(const mc_datetime_t *dt);

/* Standby after @p seconds without touch (0 = never, at most a day), standby
 * now, switching off (MC_ERR_INVALID_STATE while USB keeps it on). */
MC_IMPORT(mc_power_set_idle) mc_err_t mc_power_set_idle(uint32_t seconds);
MC_IMPORT(mc_power_sleep) mc_err_t mc_power_sleep(void);
MC_IMPORT(mc_power_off) mc_err_t mc_power_off(void);

/* Radio settings: freq_khz, bw_x10, sf, cr and tx_dbm count, the rest is
 * ignored. MC_ERR_INVALID_STATE while another app sets the radio (managed). */
MC_IMPORT(mc_radio_set) mc_err_t mc_radio_set(const mc_radio_t *cfg);

/* Developer mode (unsigned apps from the card): 1/0 or an error; switching
 * scans the card again. */
MC_IMPORT(mc_devmode_get) int32_t mc_devmode_get(void);
MC_IMPORT(mc_devmode_set) mc_err_t mc_devmode_set(int32_t on);

/* Store (needs INSTALL). The catalog is a signed index.json on the card. */
#define MC_STORE_AVAILABLE 0 /* not installed */
#define MC_STORE_INSTALLED 1 /* this version is installed */
#define MC_STORE_UPDATE    2 /* an older version is installed */
#define MC_STORE_NEEDS_OS  3 /* needs a newer OS */

typedef struct {
    char id[64];
    char name[32];
    char version[16];      /* in the catalog (installed apps: installed) */
    char installed[16];    /* "" if not installed */
    char category[24];
    char description[200];
    uint32_t caps;         /* MC_CAP_* bits of the OS */
    uint32_t new_caps;     /* capabilities an update adds */
    uint32_t size_kib;
    uint8_t state;         /* MC_STORE_* */
    bool verified;         /* installed: signed by a trusted catalog key */
    bool is_lang;          /* a language pack */
    char lang[8];
    bool is_keyboard;      /* a keyboard layout */
    char layout[16];
    bool has_prev;         /* the version before the last update is kept */
    char prev_version[16]; /* its version, "" if unknown */
} mc_store_entry_t;

typedef struct {
    char name[32];
    int64_t timestamp;     /* seconds since 1970 */
    uint32_t count;        /* entries */
} mc_store_info_t;

/* Reads the catalog and checks its signature (MC_ERR_DENIED: unsigned, an
 * unknown key or older than the last one). */
MC_IMPORT(mc_store_load) mc_err_t mc_store_load(mc_store_info_t *out);
MC_IMPORT(mc_store_entry) mc_err_t mc_store_entry(uint32_t index, mc_store_entry_t *out);
/* Installed apps and packs, also those not in the catalog. */
MC_IMPORT(mc_store_installed) mc_err_t mc_store_installed(uint32_t index, mc_store_entry_t *out);
/* Install or update; MC_ERR_INVALID_STATE while the app runs. */
MC_IMPORT(mc_store_install) mc_err_t mc_store_install(const char *id);
MC_IMPORT(mc_store_remove) mc_err_t mc_store_remove(const char *id, int32_t keep_data);
/* Puts the previous version back (has_prev); the current one is kept instead. */
MC_IMPORT(mc_store_rollback) mc_err_t mc_store_rollback(const char *id);

/* Languages and keyboard layouts, built-in first. Reading is free; switching
 * needs SYSTEM (a language switch restarts the apps). */
typedef struct {
    char code[8];
    char name[32]; /* in the language itself */
} mc_lang_t;
typedef struct {
    char code[16];
    char name[32];
    bool active;   /* on the OS keyboard */
    bool current;  /* shown now */
} mc_kbd_t;
MC_IMPORT(mc_lang_info) mc_err_t mc_lang_info(uint32_t index, mc_lang_t *out);
MC_IMPORT(mc_lang_set) mc_err_t mc_lang_set(const char *code);
MC_IMPORT(mc_kbd_info) mc_err_t mc_kbd_info(uint32_t index, mc_kbd_t *out);
MC_IMPORT(mc_kbd_set_active) mc_err_t mc_kbd_set_active(const char *code, int32_t on);

/* Display: refresh mode 0 = changed area (default), 1 = whole frame, 2 = full
 * refreshes only. Reading is free. */
typedef struct {
    uint32_t mode;
    uint32_t partial_limit;      /* a full refresh follows after this many partial ones */
    uint32_t partial_since_full;
    uint32_t refreshes;          /* since boot */
    uint32_t crisp;              /* 1 = text without gray edges (a test) */
} mc_display_t;
MC_IMPORT(mc_display_info) mc_err_t mc_display_info(mc_display_t *out);
MC_IMPORT(mc_display_set_mode) mc_err_t mc_display_set_mode(uint32_t mode);
/* Crisp text: smoothed edges of text become black or white (no dot pattern
 * in partial refreshes). Stored. */
MC_IMPORT(mc_display_set_crisp) mc_err_t mc_display_set_crisp(int32_t on);

/* ---- gate ABI 0.23: network, OS updates ------------------------------------
 * os_min "0.23". Downloads need NET; reading the network state is free;
 * switching WLAN, choosing the network and OS updates need SYSTEM; loading
 * the store catalog needs INSTALL.
 */
#define MC_NET_OFF        0
#define MC_NET_IDLE       1 /* on, no network or not in range */
#define MC_NET_CONNECTING 2
#define MC_NET_CONNECTED  3
#define MC_NET_FAILED     4 /* wrong password or not reachable */

typedef struct {
    uint8_t state;       /* MC_NET_* */
    uint8_t enabled;     /* WLAN switched on */
    int8_t rssi;         /* dBm while connected */
    uint8_t time_synced; /* the clock came from NTP */
    char ssid[33];       /* stored network, "" = none */
    char ip[16];
    uint8_t reserved[3];
} mc_net_t;

typedef struct {
    char ssid[33];
    int8_t rssi;
    uint8_t secure;
    uint8_t reserved;
} mc_net_ap_t;

MC_IMPORT(mc_net_info) mc_err_t mc_net_info(mc_net_t *out);
MC_IMPORT(mc_net_set_enabled) mc_err_t mc_net_set_enabled(int32_t on);
/* Up to @p max (1..32) networks, strongest first: the count or an error. */
MC_IMPORT(mc_net_scan) int32_t mc_net_scan(mc_net_ap_t *out, uint32_t max);
/* Stores the network and joins it; watch mc_net_info for the result.
 * The password has 8..63 characters, "" for open networks. */
MC_IMPORT(mc_net_connect) mc_err_t mc_net_connect(const char *ssid, const char *password);
MC_IMPORT(mc_net_forget) mc_err_t mc_net_forget(void);
/* GET https:// or http:// into @p buf: the length or an error
 * (MC_ERR_INVALID_STATE offline, MC_ERR_FULL too large, MC_ERR_NOT_FOUND
 * for 404). Blocks until done. Needs NET. */
MC_IMPORT(mc_net_get) int32_t mc_net_get(const char *url, void *buf, uint32_t size);

#define MC_OTA_IDLE        0
#define MC_OTA_CHECKING    1
#define MC_OTA_UP_TO_DATE  2
#define MC_OTA_AVAILABLE   3
#define MC_OTA_DOWNLOADING 4
#define MC_OTA_READY       5 /* starts with the restart */
#define MC_OTA_FAILED      6

typedef struct {
    uint8_t state;       /* MC_OTA_* */
    uint8_t reserved[3];
    char current[16];
    char available[16];
    uint32_t size;       /* bytes of the new image */
    uint32_t done;
    int32_t error;       /* of the last check or install */
} mc_ota_t;

MC_IMPORT(mc_ota_info) mc_err_t mc_ota_info(mc_ota_t *out);
MC_IMPORT(mc_ota_check) mc_err_t mc_ota_check(void);     /* blocks */
MC_IMPORT(mc_ota_install) mc_err_t mc_ota_install(void); /* blocks for minutes */
MC_IMPORT(mc_ota_restart) mc_err_t mc_ota_restart(void);
/* Loads the store catalog from the network onto the card (INSTALL). */
MC_IMPORT(mc_store_refresh) mc_err_t mc_store_refresh(void);

/* The OS copies these structs byte for byte. */
_Static_assert(sizeof(mc_sysinfo_t) == 36, "ABI: mc_sysinfo_t");
_Static_assert(sizeof(mc_power_info_t) == 12, "ABI: mc_power_info_t");
_Static_assert(sizeof(mc_alarm_t) == 5, "ABI: mc_alarm_t");
_Static_assert(sizeof(mc_mesh_info_t) == 52, "ABI: mc_mesh_info_t");
_Static_assert(sizeof(mc_mesh_contact_t) == 44, "ABI: mc_mesh_contact_t");
_Static_assert(sizeof(mc_mesh_message_t) == 212, "ABI: mc_mesh_message_t");
_Static_assert(sizeof(mc_mesh_channel_t) == 80, "ABI: mc_mesh_channel_t");
_Static_assert(sizeof(mc_radio_t) == 24, "ABI: mc_radio_t");
_Static_assert(sizeof(mc_nfc_tag_t) == 48, "ABI: mc_nfc_tag_t");
_Static_assert(sizeof(mc_nfc_key_t) == 8, "ABI: mc_nfc_key_t");
_Static_assert(sizeof(mc_nfc_status_t) == 8, "ABI: mc_nfc_status_t");
_Static_assert(sizeof(mc_datetime_t) == 8, "ABI: mc_datetime_t");
_Static_assert(sizeof(mc_mesh_message_ex_t) == 220, "ABI: mc_mesh_message_ex_t");
_Static_assert(sizeof(mc_mesh_contact_info_t) == 148, "ABI: mc_mesh_contact_info_t");
_Static_assert(sizeof(mc_mesh_channel_prefs_t) == 34, "ABI: mc_mesh_channel_prefs_t");
_Static_assert(sizeof(mc_mesh_prefs_t) == 48, "ABI: mc_mesh_prefs_t");
_Static_assert(sizeof(mc_mesh_probe_t) == 52, "ABI: mc_mesh_probe_t");
_Static_assert(sizeof(mc_mesh_reading_t) == 16, "ABI: mc_mesh_reading_t");
_Static_assert(sizeof(mc_mesh_status_t) == 60, "ABI: mc_mesh_status_t");
_Static_assert(sizeof(mc_mesh_peer_t) == 12, "ABI: mc_mesh_peer_t");
_Static_assert(sizeof(mc_mesh_remote_t) == 732, "ABI: mc_mesh_remote_t");
_Static_assert(sizeof(mc_mesh_session_t) == 8, "ABI: mc_mesh_session_t");
_Static_assert(sizeof(mc_mesh_import_t) == 8, "ABI: mc_mesh_import_t");
_Static_assert(sizeof(mc_store_entry_t) == 412, "ABI: mc_store_entry_t");
_Static_assert(sizeof(mc_store_info_t) == 48, "ABI: mc_store_info_t");
_Static_assert(sizeof(mc_lang_t) == 40, "ABI: mc_lang_t");
_Static_assert(sizeof(mc_kbd_t) == 50, "ABI: mc_kbd_t");
_Static_assert(sizeof(mc_display_t) == 20, "ABI: mc_display_t");
_Static_assert(sizeof(mc_fs_usage_t) == 8, "ABI: mc_fs_usage_t");
_Static_assert(sizeof(mc_net_t) == 56, "ABI: mc_net_t");
_Static_assert(sizeof(mc_net_ap_t) == 36, "ABI: mc_net_ap_t");
_Static_assert(sizeof(mc_ota_t) == 48, "ABI: mc_ota_t");

/* ---- small helpers (no libc) --------------------------------------------- */
void *memcpy(void *dst, const void *src, size_t n);
void *memmove(void *dst, const void *src, size_t n);
void *memset(void *dst, int c, size_t n);
size_t strlen(const char *s);

/* Writes the decimal number @p v to @p buf (at least 12 bytes); returns buf. */
char *mc_itoa(int32_t v, char *buf);
/* Appends @p src to @p dst (size @p size, always NUL-terminated); returns dst. */
char *mc_strlcat(char *dst, const char *src, size_t size);

/* Text @p key in the active language (mc_text) in one of 8 buffers of 160
 * bytes that are used in turn: valid until 8 more calls. */
const char *mc_tr(const char *key);

/* Copies @p tmpl to @p buf and replaces {1} .. {9} with @p args (an index past
 * @p n gives nothing); cut at a UTF-8 boundary. Returns the length. */
size_t mc_text_fmtv(char *buf, size_t size, const char *tmpl, const char *const *args, size_t n);
/* mc_text_fmt(buf, sizeof(buf), mc_tr("count"), mc_itoa(n, num)) */
#define mc_text_fmt(buf, size, tmpl, ...)                                   \
    mc_text_fmtv((buf), (size), (tmpl), (const char *const[]){__VA_ARGS__}, \
                 sizeof((const char *const[]){__VA_ARGS__}) / sizeof(const char *))

#endif
