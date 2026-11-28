/*
 * Reader: plain text books from the card's books folder, page by page. A tap
 * on the right two thirds of the page turns forward, on the left third back.
 * The position in every book is kept, and the last book opens again. Large
 * text (the default) or normal text is chosen on the book list.
 */
#include "mosscode.h"

#define CHUNK 3072      /* bytes read per page, more than ever fits */
#define HISTORY 128     /* page starts kept for turning back */
#define MAX_BOOKS 10    /* books on the list page */

static char s_text[CHUNK + 1];
static char s_book[MC_FS_NAME_MAX];
static char s_names[MAX_BOOKS][MC_FS_NAME_MAX];
static uint32_t s_size, s_pos, s_shown;
static uint32_t s_hist[HISTORY];
static int s_hist_n;

static mc_ui_id_t s_ids[MAX_BOOKS + 8];
static int s_n_ids;
static mc_ui_id_t s_page, s_status, s_items[MAX_BOOKS], s_large_switch;
static int s_n_items;
static bool s_reading;
static int32_t s_large = 1;

/* ---- helpers --------------------------------------------------------------- */

static void str_copy(char *dst, const char *src, uint32_t size)
{
    uint32_t i = 0;
    for (; src[i] && i + 1 < size; i++) {
        dst[i] = src[i];
    }
    dst[i] = '\0';
}

static int ends_with_txt(const char *s)
{
    uint32_t n = strlen(s);
    if (n < 4) {
        return 0;
    }
    const char *e = s + n - 4;
    return e[0] == '.' && (e[1] | 0x20) == 't' && (e[2] | 0x20) == 'x' && (e[3] | 0x20) == 't';
}

/* Key of the stored position of a book: "p" + 8 hex digits of its name's hash. */
static void pos_key(const char *name, char key[10])
{
    uint32_t h = 2166136261u;
    for (; *name; name++) {
        h = (h ^ (uint8_t)*name) * 16777619u;
    }
    static const char hex[] = "0123456789abcdef";
    key[0] = 'p';
    for (int i = 0; i < 8; i++) {
        key[1 + i] = hex[(h >> (28 - 4 * i)) & 15];
    }
    key[9] = '\0';
}

/* Length of a valid UTF-8 sequence at p (n bytes left), 0 if invalid or cut. */
static uint32_t utf8_len(const uint8_t *p, uint32_t n)
{
    uint32_t len = p[0] < 0x80 ? 1 : (p[0] & 0xE0) == 0xC0 ? 2 : (p[0] & 0xF0) == 0xE0 ? 3 : (p[0] & 0xF8) == 0xF0 ? 4 : 0;
    if (len == 0 || len > n) {
        return 0;
    }
    for (uint32_t i = 1; i < len; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            return 0;
        }
    }
    return len;
}

/* Makes the text printable without changing its length, so byte counts of the
 * page stay file offsets: tabs and CR become spaces, broken UTF-8 '?'. A
 * character cut at the end of the chunk is left out. Returns the length. */
static uint32_t clean(uint8_t *t, uint32_t n, bool at_end)
{
    uint32_t i = 0;
    while (i < n) {
        if (t[i] < 0x20 && t[i] != '\n') {
            t[i++] = ' ';
            continue;
        }
        uint32_t l = utf8_len(t + i, n - i);
        if (l == 0) {
            if (!at_end && n - i < 4 && t[i] >= 0xC0) {
                break; /* probably cut by the chunk: next page */
            }
            t[i++] = '?';
            continue;
        }
        i += l;
    }
    return i;
}

/* ---- pages ----------------------------------------------------------------- */

static mc_ui_id_t add(int32_t kind, const char *text)
{
    mc_ui_id_t id = 0;
    if (mc_ui_add(MC_UI_ROOT, kind, text, &id) == MC_OK && s_n_ids < (int)(sizeof(s_ids) / sizeof(s_ids[0]))) {
        s_ids[s_n_ids++] = id;
    }
    return id;
}

static void clear(void)
{
    for (int i = 0; i < s_n_ids; i++) {
        mc_ui_remove(s_ids[i]);
    }
    s_n_ids = 0;
    s_n_items = 0;
}

static void save_pos(void)
{
    if (!s_reading) {
        return;
    }
    char key[10];
    pos_key(s_book, key);
    mc_kv_set(key, &s_pos, sizeof(s_pos));
}

static void show_text(void)
{
    uint32_t n = s_size - s_pos < CHUNK ? s_size - s_pos : CHUNK;
    int32_t got = mc_fs_read(MC_FS_BOOKS, s_book, s_pos, s_text, n);
    if (got < 0) {
        mc_ui_set_text(s_page, "Das Buch lässt sich nicht lesen.");
        s_shown = 0;
        return;
    }
    uint32_t len = clean((uint8_t *)s_text, (uint32_t)got, s_pos + (uint32_t)got >= s_size);
    s_text[len] = '\0';
    mc_ui_set_text(s_page, s_text);
    int32_t shown = 0;
    mc_ui_get_value(s_page, &shown);
    s_shown = shown > 0 ? (uint32_t)shown : len; /* a huge word: show it anyway */

    char status[96] = "\xE2\x86\x90 B\xC3\xBC" "cher \xC2\xB7 "; /* "← Bücher · " */
    char num[12];
    uint32_t end = s_pos + s_shown;
    mc_strlcat(status, mc_itoa(s_size ? (int32_t)((uint64_t)end * 100 / s_size) : 100, num), sizeof(status));
    mc_strlcat(status, " %", sizeof(status));
    mc_ui_set_text(s_status, status);
    save_pos();
}

static void open_book(const char *name)
{
    int32_t size = mc_fs_size(MC_FS_BOOKS, name);
    if (size < 0) {
        return;
    }
    str_copy(s_book, name, sizeof(s_book));
    s_size = (uint32_t)size;
    s_pos = 0;
    char key[10];
    pos_key(s_book, key);
    uint32_t saved = 0;
    if (mc_kv_get(key, &saved, sizeof(saved)) == (int32_t)sizeof(saved) && saved < s_size) {
        s_pos = saved;
    }
    mc_kv_set("last", s_book, strlen(s_book) + 1);
    s_hist_n = 0;

    clear();
    s_reading = true;
    s_page = add(MC_UI_PAGE, "");
    mc_ui_set_value(s_page, s_large); /* older systems know one size only */
    mc_ui_id_t list = add(MC_UI_LIST, 0);
    mc_ui_add(list, MC_UI_LIST_ITEM, "", &s_status);
    show_text();
}

static void next_page(void)
{
    if (s_pos + s_shown >= s_size) {
        return; /* the end */
    }
    if (s_hist_n == HISTORY) {
        memmove(s_hist, s_hist + 1, sizeof(s_hist) - sizeof(s_hist[0]));
        s_hist_n--;
    }
    s_hist[s_hist_n++] = s_pos;
    s_pos += s_shown;
    show_text();
}

static void prev_page(void)
{
    if (s_hist_n > 0) {
        s_pos = s_hist[--s_hist_n];
    } else if (s_pos > 0) {
        /* Opened in the middle: go back about one page, to a line start. */
        uint32_t back = s_shown ? s_shown : CHUNK / 2;
        uint32_t from = s_pos > back ? s_pos - back : 0;
        if (from > 0) {
            uint32_t n = s_pos - from < 200 ? s_pos - from : 200;
            int32_t got = mc_fs_read(MC_FS_BOOKS, s_book, from, s_text, n);
            for (int32_t i = 0; i < got; i++) {
                if (s_text[i] == '\n' || s_text[i] == ' ') {
                    from += (uint32_t)i + 1;
                    break;
                }
            }
        }
        s_pos = from;
    } else {
        return;
    }
    show_text();
}

static void show_books(void)
{
    save_pos();
    s_reading = false;
    clear();
    add(MC_UI_HEADING, "B\xC3\xBC" "cher");
    mc_ui_id_t list = add(MC_UI_LIST, 0);
    char name[MC_FS_NAME_MAX];
    for (uint32_t i = 0; s_n_items < MAX_BOOKS; i++) {
        int32_t r = mc_fs_list(MC_FS_BOOKS, i, name, sizeof(name));
        if (r < 0) {
            break;
        }
        if (!ends_with_txt(name)) {
            continue;
        }
        str_copy(s_names[s_n_items], name, MC_FS_NAME_MAX);
        name[strlen(name) - 4] = '\0'; /* without ".txt" */
        mc_ui_add(list, MC_UI_LIST_ITEM, name, &s_items[s_n_items]);
        s_n_items++;
    }
    if (s_n_items == 0) {
        add(MC_UI_TEXT, "Noch keine B\xC3\xBC" "cher. Lege Textdateien (.txt, UTF-8) in den Ordner "
                        "\xE2\x80\x9E" "books\xE2\x80\x9C auf der SD-Karte.");
    }
    s_large_switch = add(MC_UI_SWITCH, "Gro\xC3\x9F" "e Schrift");
    mc_ui_set_value(s_large_switch, s_large);
}

MC_APP_MAIN
{
    mc_ui_id_t probe;
    if (mc_ui_add(MC_UI_ROOT, MC_UI_TEXT, "", &probe) != MC_OK) {
        return MC_OK; /* no display */
    }
    mc_ui_remove(probe);

    int32_t large = 1;
    if (mc_kv_get("large", &large, sizeof(large)) == (int32_t)sizeof(large)) {
        s_large = large ? 1 : 0;
    }
    char last[MC_FS_NAME_MAX];
    int32_t n = mc_kv_get("last", last, sizeof(last));
    if (n > 0 && last[n - 1] == '\0' && mc_fs_size(MC_FS_BOOKS, last) >= 0) {
        open_book(last);
    } else {
        show_books();
    }

    for (;;) {
        mc_ui_event_t ev;
        if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
            save_pos();
            return MC_OK;
        }
        if (ev.kind == MC_UI_EV_BACKGROUND) {
            save_pos();
        } else if (ev.kind == MC_UI_EV_CHANGE && !s_reading && ev.id == s_large_switch) {
            s_large = ev.value ? 1 : 0;
            mc_kv_set("large", &s_large, sizeof(s_large));
            continue;
        } else if (ev.kind != MC_UI_EV_CLICK) {
            continue;
        }
        if (s_reading && ev.id == s_page) {
            if (ev.value < 33) {
                prev_page();
            } else {
                next_page();
            }
        } else if (s_reading && ev.id == s_status) {
            show_books();
        } else {
            for (int i = 0; i < s_n_items; i++) {
                if (ev.id == s_items[i]) {
                    open_book(s_names[i]);
                    break;
                }
            }
        }
    }
}
