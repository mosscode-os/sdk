/*
 * Name badge for 40C3 "Model Citizens": a citizen avatar (body, head, eyes,
 * nose and mouth from the citizen creator of the congress), "HELLO my name
 * is" and a name, in the colours and fonts of the 40C3 styleguide, over the
 * whole screen. Shows how an app draws its own picture (CANVAS) and reads
 * the files it brings in its package (assets/, made by tools/gen_assets.py).
 *
 * A tap on the badge opens the editor: a tap on a row changes that part
 * (left half back, right half forward; after the last one comes "nichts",
 * no part of that kind), "NAME" asks for the name with the
 * OS keyboard, "FERTIG" shows the badge again. A long press leads back to
 * the home screen, as on every canvas. In standby the badge stays visible.
 */
#include "mosscode.h"

#define W MC_CANVAS_W
#define H MC_CANVAS_H
#define BLACK MC_CANVAS_BLACK
#define LIGHT MC_CANVAS_LIGHT
#define WHITE MC_CANVAS_WHITE

/* Layout (tools/preview.py draws the badge with the same numbers). */
#define MARGIN 16
#define HEAD_Y 14     /* logo and motto */
#define AV_Y 84       /* top of the avatar area; the frame starts lower */
#define GAP 14
#define NAME_H 132    /* white box with the name */
#define ROW_H 46      /* editor rows */
#define ROW_GAP 6
#define ARROW_W 64
#define BTN_H 40

/* Fonts in assets/fonts.bin. */
enum { F_HELLO = 0, F_NAME = 1, F_NAME_LAST = 5, F_LABEL = 6, F_SMALL = 7, F_TITLE = 8 };

/* Slots in drawing order, as in assets/citizen.bin. */
enum { S_BODY, S_HEAD, S_MOUTH, S_NOSE, S_EYES, SLOTS };
#define SLOT_LOGO 7

#define NAME_MAX 64   /* bytes of UTF-8 */
#define PARTS_MAX 64
#define FONTS_MAX 12
#define GLYPHS_MAX 200
#define AREA_W_MAX 400
#define STRIPE 20     /* rows composed at a time */

static const char CITIZEN[] = "citizen.bin";
static const char FONTS[] = "fonts.bin";

/* ---- state ---------------------------------------------------------------- */

typedef struct {
    uint8_t version;
    uint8_t part[SLOTS];   /* index in the slot; the slot's count means none */
    uint8_t len;
    char name[NAME_MAX];
} badge_t;

static badge_t s_badge;
static enum { M_BADGE, M_EDIT, M_NAME } s_mode;
static mc_ui_id_t s_input, s_ok;

static void save(void)
{
    s_badge.version = 1;
    s_badge.len = (uint8_t)strlen(s_badge.name);
    mc_kv_set("badge", &s_badge, sizeof(s_badge));
}

static void load(void)
{
    badge_t b;
    memset(&s_badge, 0, sizeof(s_badge));
    s_badge.part[S_BODY] = 3;  /* hoodie, round head, mouth 8, nose 3, eyes 9: the creator's starter */
    s_badge.part[S_HEAD] = 3;
    s_badge.part[S_MOUTH] = 8;
    s_badge.part[S_NOSE] = 3;
    s_badge.part[S_EYES] = 9;
    if (mc_kv_get("badge", &b, sizeof(b)) == (int32_t)sizeof(b) && b.version == 1 && b.len < NAME_MAX) {
        b.name[b.len] = '\0';
        s_badge = b;
    }
}

/* ---- assets ----------------------------------------------------------------- */

typedef struct {
    uint8_t slot;
    int16_t x, y;
    uint16_t w, h;
    uint32_t off, size;
} part_t;

static part_t s_parts[PARTS_MAX];
static int s_count[SLOTS], s_first[SLOTS];
static int s_logo = -1;
static int s_area_w, s_area_h, s_frame_y, s_frame_px;

typedef struct {
    uint8_t px, ascent;
    uint16_t count;
    uint32_t table;
} font_t;

typedef struct {
    uint16_t code;
    uint8_t w, h;
    int8_t x0, y0;
    uint8_t adv;
    uint32_t off;
} glyph_t;

static font_t s_fonts[FONTS_MAX];
static uint8_t s_table[GLYPHS_MAX * 12]; /* glyph table of one font */
static int s_table_font = -1;

static uint8_t s_scratch[2048];          /* glyph bits, asset headers */
static uint8_t s_px[2048];               /* 2-bit pixels on their way to the canvas */
static uint8_t s_stripe[STRIPE * (AREA_W_MAX / 4)];

static uint16_t rd16(const uint8_t *p)
{
    return (uint16_t)(p[0] | p[1] << 8);
}

static uint32_t rd32(const uint8_t *p)
{
    return (uint32_t)p[0] | (uint32_t)p[1] << 8 | (uint32_t)p[2] << 16 | (uint32_t)p[3] << 24;
}

static bool read_exact(const char *file, uint32_t off, void *buf, uint32_t len)
{
    return mc_asset_read(file, off, buf, len) == (int32_t)len;
}

static bool load_citizen(void)
{
    uint8_t *h = s_scratch;
    if (!read_exact(CITIZEN, 0, h, 16) || h[0] != 'C' || h[1] != 'Z' || h[2] != 'N' || h[3] != '1') {
        return false;
    }
    int n = rd16(h + 4);
    s_area_w = rd16(h + 6);
    s_area_h = rd16(h + 8);
    s_frame_y = rd16(h + 12);
    s_frame_px = rd16(h + 14);
    if (n > PARTS_MAX || s_area_w > AREA_W_MAX || s_area_w <= 0 || s_area_h <= 0) {
        return false;
    }
    for (int i = 0; i < n; i++) {
        uint8_t *e = s_scratch;
        if (!read_exact(CITIZEN, 16 + 32 * (uint32_t)i, e, 32)) {
            return false;
        }
        part_t *p = &s_parts[i];
        p->slot = e[0];
        p->x = (int16_t)rd16(e + 2);
        p->y = (int16_t)rd16(e + 4);
        p->w = rd16(e + 6);
        p->h = rd16(e + 8);
        p->off = rd32(e + 12);
        p->size = rd32(e + 16);
        if (p->slot < SLOTS) {
            if (!s_count[p->slot]) {
                s_first[p->slot] = i;
            }
            s_count[p->slot]++;
        } else if (p->slot == SLOT_LOGO) {
            s_logo = i;
        }
    }
    for (int s = 0; s < SLOTS; s++) {
        if (!s_count[s]) {
            return false;
        }
        if (s_badge.part[s] > s_count[s]) {
            s_badge.part[s] = 0;
        }
    }
    return s_logo >= 0;
}

static bool load_fonts(void)
{
    uint8_t *h = s_scratch;
    if (!read_exact(FONTS, 0, h, 8) || h[0] != 'F' || h[1] != 'N' || h[2] != 'T' || h[3] != '1') {
        return false;
    }
    int n = rd16(h + 4);
    for (int i = 0; i < n; i++) {
        if (!read_exact(FONTS, 8 + 16 * (uint32_t)i, h, 16) || h[0] >= FONTS_MAX) {
            return false;
        }
        font_t *f = &s_fonts[h[0]];
        f->px = h[1];
        f->ascent = h[2];
        f->count = rd16(h + 4);
        f->table = rd32(h + 8);
        if (f->count > GLYPHS_MAX) {
            return false;
        }
    }
    return s_fonts[F_HELLO].count && s_fonts[F_LABEL].count && s_fonts[F_TITLE].count;
}

/* ---- text ------------------------------------------------------------------- */

/* Next code point of UTF-8 text (bad bytes count as '?'). */
static uint32_t utf8_next(const char **s)
{
    const uint8_t *p = (const uint8_t *)*s;
    uint32_t c = p[0];
    int n = c < 0x80 ? 0 : (c & 0xE0) == 0xC0 ? 1 : (c & 0xF0) == 0xE0 ? 2 : (c & 0xF8) == 0xF0 ? 3 : -1;
    if (n < 0) {
        *s += 1;
        return '?';
    }
    c &= n == 0 ? 0x7F : 0x3F >> n;
    for (int i = 1; i <= n; i++) {
        if ((p[i] & 0xC0) != 0x80) {
            *s += i;
            return '?';
        }
        c = c << 6 | (p[i] & 0x3F);
    }
    *s += n + 1;
    return c;
}

static bool glyph(int font, uint32_t code, glyph_t *g)
{
    const font_t *f = &s_fonts[font];
    if (s_table_font != font) {
        if (!f->count || !read_exact(FONTS, f->table, s_table, 12u * f->count)) {
            return false;
        }
        s_table_font = font;
    }
    for (int pass = 0; pass < 2; pass++) {
        for (int i = 0; i < f->count; i++) {
            const uint8_t *t = s_table + 12 * i;
            if (rd16(t) == code) {
                g->code = (uint16_t)code;
                g->w = t[2];
                g->h = t[3];
                g->x0 = (int8_t)t[4];
                g->y0 = (int8_t)t[5];
                g->adv = t[6];
                g->off = rd32(t + 8);
                return true;
            }
        }
        code = '?'; /* not in the font */
    }
    return false;
}

typedef struct {
    int width;
    int top, bottom; /* ink, from the ascender line */
} extent_t;

static extent_t measure(int font, const char *s)
{
    extent_t e = {0, 1000, -1000};
    glyph_t g;
    while (*s) {
        if (!glyph(font, utf8_next(&s), &g)) {
            continue;
        }
        e.width += g.adv;
        if (g.h) {
            e.top = g.y0 < e.top ? g.y0 : e.top;
            e.bottom = g.y0 + g.h > e.bottom ? g.y0 + g.h : e.bottom;
        }
    }
    if (e.top > e.bottom) {
        e.top = e.bottom = 0;
    }
    return e;
}

static void put2(uint8_t *row, int x, int v)
{
    int shift = 6 - 2 * (x & 3);
    row[x >> 2] = (uint8_t)((row[x >> 2] & ~(3 << shift)) | v << shift);
}

/* One glyph as an opaque box: ink in fg, the rest bg. */
static void draw_glyph(const glyph_t *g, int x, int y, int fg, int bg)
{
    uint32_t stride1 = (g->w + 7u) / 8u, stride2 = (g->w + 3u) / 4u;
    if (!g->w || !g->h || stride1 * g->h > sizeof(s_scratch) || !read_exact(FONTS, g->off, s_scratch, stride1 * g->h)) {
        return;
    }
    int rows = (int)(sizeof(s_px) / stride2);
    for (int r0 = 0; r0 < g->h; r0 += rows) {
        int n = g->h - r0 < rows ? g->h - r0 : rows;
        memset(s_px, bg * 0x55, stride2 * (uint32_t)n);
        for (int r = 0; r < n; r++) {
            const uint8_t *bits = s_scratch + (uint32_t)(r0 + r) * stride1;
            uint8_t *row = s_px + (uint32_t)r * stride2;
            for (int c = 0; c < g->w; c++) {
                if (bits[c >> 3] & (0x80 >> (c & 7))) {
                    put2(row, c, fg);
                }
            }
        }
        mc_canvas_draw(x + g->x0, y + g->y0 + r0, g->w, n, s_px, stride2 * (uint32_t)n);
    }
}

/* Text with its ascender line at y. */
static void draw_text(int font, const char *s, int x, int y, int fg, int bg)
{
    glyph_t g;
    while (*s) {
        if (glyph(font, utf8_next(&s), &g)) {
            draw_glyph(&g, x, y, fg, bg);
            x += g.adv;
        }
    }
}

/* Text centred in [x0, x0 + w), its ink starting at top. Returns the ink bottom. */
static int draw_centered(int font, const char *s, int x0, int w, int top, int fg, int bg)
{
    extent_t e = measure(font, s);
    draw_text(font, s, x0 + (w - e.width) / 2, top - e.top, fg, bg);
    return top + e.bottom - e.top;
}

/* ---- avatar: run-length coded layers, composed in stripes ----------------------- */

typedef struct {
    const part_t *p;
    int force;        /* level for every pixel, or -1 for the part's own */
    uint32_t pos;     /* bytes read from the part */
    uint16_t have, at;
    uint8_t buf[256];
} layer_t;

static layer_t s_layers[SLOTS];
static const uint8_t LEVEL_OF[4] = {0, BLACK, LIGHT, WHITE}; /* asset level -> canvas */

static void layer_start(layer_t *l, const part_t *p, int force)
{
    l->p = p;
    l->force = force;
    l->pos = 0;
    l->have = l->at = 0;
}

static int layer_byte(layer_t *l)
{
    if (l->at == l->have) {
        uint32_t left = l->p->size - l->pos;
        uint32_t n = left < sizeof(l->buf) ? left : sizeof(l->buf);
        int32_t got = n ? mc_asset_read(CITIZEN, l->p->off + l->pos, l->buf, n) : 0;
        if (got <= 0) {
            return -1;
        }
        l->pos += (uint32_t)got;
        l->have = (uint16_t)got;
        l->at = 0;
    }
    return l->buf[l->at++];
}

/* Row ay of the area: paints the layer's pixels of that row into row. */
static void layer_row(layer_t *l, uint8_t *row, int ay, int area_w)
{
    const part_t *p = l->p;
    if (!p || ay < p->y || ay >= p->y + p->h) {
        return;
    }
    for (int x = 0; x < p->w;) {
        int b = layer_byte(l);
        if (b < 0) {
            l->p = NULL; /* broken data: the rest of this part stays empty */
            return;
        }
        int v = b >> 6, n = (b & 63) + 1;
        if (v) {
            int level = l->force >= 0 ? l->force : LEVEL_OF[v];
            for (int k = 0; k < n; k++) {
                int ax = p->x + x + k;
                if (ax >= 0 && ax < area_w) {
                    put2(row, ax, level);
                }
            }
        }
        x += n;
    }
}

/* Composes the layers on black into a w x h area at ox/oy, with the frame if asked. */
static void compose(int ox, int oy, int w, int h, bool frame, layer_t *layers, int n)
{
    uint32_t stride = ((uint32_t)w + 3u) / 4u;
    for (int y0 = 0; y0 < h; y0 += STRIPE) {
        int rows = h - y0 < STRIPE ? h - y0 : STRIPE;
        memset(s_stripe, 0, stride * (uint32_t)rows); /* BLACK */
        for (int r = 0; r < rows; r++) {
            int ay = y0 + r;
            uint8_t *row = s_stripe + (uint32_t)r * stride;
            if (frame && ay >= s_frame_y && ay < s_frame_y + w) {
                bool band = ay < s_frame_y + s_frame_px || ay >= s_frame_y + w - s_frame_px;
                for (int x = 0; x < w; x++) {
                    if (band || x < s_frame_px || x >= w - s_frame_px) {
                        put2(row, x, LIGHT);
                    }
                }
            }
            for (int i = 0; i < n; i++) {
                layer_row(&layers[i], row, ay, w);
            }
        }
        mc_canvas_draw(ox, oy + y0, w, rows, s_stripe, stride * (uint32_t)rows);
    }
}

static void draw_avatar(void)
{
    for (int s = 0; s < SLOTS; s++) {
        bool none = s_badge.part[s] >= s_count[s];
        layer_start(&s_layers[s], none ? NULL : &s_parts[s_first[s] + s_badge.part[s]], -1);
    }
    compose((W - s_area_w) / 2, AV_Y, s_area_w, s_area_h, true, s_layers, SLOTS);
}

/* Logo and a title beside it. */
static void draw_header(const char *title)
{
    const part_t *p = &s_parts[s_logo];
    layer_start(&s_layers[0], p, LIGHT);
    compose(MARGIN, HEAD_Y, p->x + p->w, p->y + p->h, false, s_layers, 1);
    extent_t e = measure(F_TITLE, title);
    int top = HEAD_Y + p->y + (p->h - (e.bottom - e.top)) / 2;
    draw_text(F_TITLE, title, MARGIN + p->x + p->w + 14, top - e.top, WHITE, BLACK);
}

/* ---- badge -------------------------------------------------------------------- */

/* Splits the name at the space that makes the longer line shortest; -1 if none. */
static int best_split(int font, char *name)
{
    int best = -1, best_w = 0;
    for (int i = 0; name[i]; i++) {
        if (name[i] != ' ') {
            continue;
        }
        name[i] = '\0';
        int a = measure(font, name).width, b = measure(font, name + i + 1).width;
        name[i] = ' ';
        int wmax = a > b ? a : b;
        if (best < 0 || wmax < best_w) {
            best = i;
            best_w = wmax;
        }
    }
    return best;
}

static void draw_name(int by)
{
    static char name[NAME_MAX];
    int inner = W - 2 * MARGIN - 32;
    memcpy(name, s_badge.name, sizeof(name));
    if (!name[0]) {
        memcpy(name, "?", 2);
    }
    /* one line, as large as it fits */
    for (int f = F_NAME; f <= F_NAME_LAST; f++) {
        int wn = measure(f, name).width;
        if (wn <= inner) {
            extent_t hg = measure(f, "Hg"), cap = measure(f, "H");
            int y = by + (NAME_H - (hg.bottom - cap.top)) / 2 - cap.top;
            draw_text(f, name, MARGIN + (W - 2 * MARGIN - wn) / 2, y, BLACK, WHITE);
            return;
        }
    }
    /* two lines at a space */
    for (int f = F_NAME + 1; f <= F_NAME_LAST; f++) {
        int at = best_split(f, name);
        if (at < 0) {
            break;
        }
        name[at] = '\0';
        extent_t hg = measure(f, "Hg"), cap = measure(f, "H");
        int lh = hg.bottom - cap.top, gap = 8;
        int wa = measure(f, name).width, wb = measure(f, name + at + 1).width;
        if ((wa <= inner && wb <= inner && 2 * lh + gap <= NAME_H - 12) || f == F_NAME_LAST) {
            int y = by + (NAME_H - 2 * lh - gap) / 2 - cap.top;
            draw_text(f, name, MARGIN + (W - 2 * MARGIN - wa) / 2, y, BLACK, WHITE);
            draw_text(f, name + at + 1, MARGIN + (W - 2 * MARGIN - wb) / 2, y + lh + gap, BLACK, WHITE);
            return;
        }
        name[at] = ' ';
    }
    /* cut it short */
    int n = (int)strlen(name);
    while (n > 1 && measure(F_NAME_LAST, name).width > inner) {
        do {
            n--;
        } while (n > 0 && ((uint8_t)name[n] & 0xC0) == 0x80);
        name[n] = '\0';
    }
    extent_t hg = measure(F_NAME_LAST, "Hg"), cap = measure(F_NAME_LAST, "H");
    int y = by + (NAME_H - (hg.bottom - cap.top)) / 2 - cap.top;
    draw_text(F_NAME_LAST, name, MARGIN + (W - 2 * MARGIN - measure(F_NAME_LAST, name).width) / 2, y, BLACK, WHITE);
}

static void draw_badge(void)
{
    mc_canvas_fill(0, 0, W, H, BLACK);
    draw_header("MODEL_ CITIZENS");
    draw_avatar();
    int by = H - MARGIN - NAME_H;
    mc_canvas_fill(MARGIN, by, W - 2 * MARGIN, NAME_H, WHITE);
    draw_name(by);
    extent_t my = measure(F_LABEL, "my name is");
    int my_top = by - GAP - (my.bottom - my.top);
    draw_centered(F_LABEL, "my name is", 0, W, my_top, WHITE, BLACK);
    extent_t he = measure(F_HELLO, "HELLO");
    int av_bottom = AV_Y + s_area_h;
    draw_centered(F_HELLO, "HELLO", 0, W, av_bottom + (my_top - GAP / 2 - av_bottom - (he.bottom - he.top)) / 2,
                  LIGHT, BLACK);
    mc_canvas_flush();
}

/* ---- editor ------------------------------------------------------------------- */

/* Rows from top to bottom, as the parts sit in the face. */
static const uint8_t ROW_SLOT[SLOTS] = {S_HEAD, S_EYES, S_NOSE, S_MOUTH, S_BODY};
static const char *const ROW_LABEL[SLOTS] = {"KOPF", "AUGEN", "NASE", "MUND", "KÖRPER"};

static int row_y(int r)
{
    return AV_Y + s_area_h + 10 + r * (ROW_H + ROW_GAP);
}

static int buttons_y(void)
{
    return row_y(SLOTS) + 2;
}

static void outline(int x, int y, int w, int h, int t, int level)
{
    mc_canvas_fill(x, y, w, t, level);
    mc_canvas_fill(x, y + h - t, w, t, level);
    mc_canvas_fill(x, y, t, h, level);
    mc_canvas_fill(x + w - t, y, t, h, level);
}

static void draw_row(int r)
{
    int y = row_y(r), s = ROW_SLOT[r];
    mc_canvas_fill(0, y, W, ROW_H, BLACK);
    outline(MARGIN, y, ARROW_W, ROW_H, 3, LIGHT);
    outline(W - MARGIN - ARROW_W, y, ARROW_W, ROW_H, 3, LIGHT);
    extent_t a = measure(F_TITLE, "<");
    int top = y + (ROW_H - (a.bottom - a.top)) / 2;
    draw_centered(F_TITLE, "<", MARGIN, ARROW_W, top, LIGHT, BLACK);
    draw_centered(F_TITLE, ">", W - MARGIN - ARROW_W, ARROW_W, top, LIGHT, BLACK);

    char count[12], num[12];
    count[0] = '\0';
    if (s_badge.part[s] >= s_count[s]) {
        mc_strlcat(count, "nichts", sizeof(count));
    } else {
        mc_strlcat(count, mc_itoa(s_badge.part[s] + 1, num), sizeof(count));
        mc_strlcat(count, "/", sizeof(count));
        mc_strlcat(count, mc_itoa(s_count[s], num), sizeof(count));
    }
    extent_t l = measure(F_LABEL, ROW_LABEL[r]), c = measure(F_LABEL, count);
    int space = 18, x = (W - l.width - space - c.width) / 2;
    int line = y + (ROW_H - (measure(F_LABEL, "H").bottom - measure(F_LABEL, "H").top)) / 2 -
               measure(F_LABEL, "H").top;
    draw_text(F_LABEL, ROW_LABEL[r], x, line, WHITE, BLACK);
    draw_text(F_LABEL, count, x + l.width + space, line, LIGHT, BLACK);
}

static void draw_buttons(void)
{
    int y = buttons_y(), half = (W - 2 * MARGIN - 16) / 2;
    mc_canvas_fill(0, y, W, BTN_H, BLACK);
    outline(MARGIN, y, half, BTN_H, 3, LIGHT);
    mc_canvas_fill(W - MARGIN - half, y, half, BTN_H, LIGHT);
    extent_t e = measure(F_TITLE, "NAME");
    int top = y + (BTN_H - (e.bottom - e.top)) / 2;
    draw_centered(F_TITLE, "NAME", MARGIN, half, top, LIGHT, BLACK);
    draw_centered(F_TITLE, "FERTIG", W - MARGIN - half, half, top, BLACK, LIGHT);
}

static void draw_editor(void)
{
    mc_canvas_fill(0, 0, W, H, BLACK);
    draw_header("CITIZEN_CREATOR");
    draw_avatar();
    for (int r = 0; r < SLOTS; r++) {
        draw_row(r);
    }
    draw_buttons();
    mc_canvas_flush();
}

/* ---- modes ------------------------------------------------------------------------ */

static void show_badge(void)
{
    s_mode = M_BADGE;
    mc_canvas_show(1);
    draw_badge();
}

static void show_editor(void)
{
    s_mode = M_EDIT;
    mc_canvas_show(1);
    draw_editor();
}

static void show_name_page(void)
{
    s_mode = M_NAME;
    mc_ui_set_text(s_input, s_badge.name);
    mc_canvas_show(0);
}

static void edit_tap(int x, int y)
{
    if (y >= buttons_y() - ROW_GAP / 2) {
        if (x < W / 2) {
            show_name_page();
        } else {
            save();
            show_badge();
        }
        return;
    }
    for (int r = 0; r < SLOTS; r++) {
        if (y >= row_y(r) - ROW_GAP / 2 && y < row_y(r) + ROW_H + ROW_GAP / 2) {
            int s = ROW_SLOT[r], n = s_count[s] + 1; /* the parts and "nichts" */
            s_badge.part[s] = (uint8_t)((s_badge.part[s] + (x < W / 2 ? n - 1 : 1)) % n);
            draw_avatar();
            draw_row(r);
            mc_canvas_flush();
            return;
        }
    }
}

static void take_name(void)
{
    static char text[MC_UI_INPUT_BUF];
    mc_ui_get_text(s_input, text, sizeof(text));
    /* trim spaces, keep whole characters within NAME_MAX - 1 bytes */
    const char *s = text;
    while (*s == ' ') {
        s++;
    }
    uint32_t n = strlen(s);
    while (n && s[n - 1] == ' ') {
        n--;
    }
    if (n > NAME_MAX - 1) {
        n = NAME_MAX - 1;
        while (n && ((uint8_t)s[n] & 0xC0) == 0x80) {
            n--;
        }
    }
    memcpy(s_badge.name, s, n);
    s_badge.name[n] = '\0';
    save();
}

static void build_name_page(void)
{
    mc_ui_add(MC_UI_ROOT, MC_UI_TEXT, "Er steht groß unten auf dem Namensschild.", 0);
    mc_ui_add(MC_UI_ROOT, MC_UI_INPUT, "Vorname oder Nick", &s_input);
    mc_ui_add(MC_UI_ROOT, MC_UI_BUTTON, "Weiter", &s_ok);
    mc_ui_add(MC_UI_ROOT, MC_UI_TEXT,
              "Auf dem Schild: Tippen öffnet die Bearbeitung, langes Drücken führt zum Start. "
              "Im Ruhezustand bleibt das Schild stehen.",
              0);
}

MC_APP_MAIN
{
    load();
    if (mc_ui_add(MC_UI_ROOT, MC_UI_HEADING, "Dein Name", 0) == MC_ERR_NOT_SUPPORTED) {
        return MC_OK; /* no display */
    }
    if (!load_citizen() || !load_fonts()) {
        mc_ui_add(MC_UI_ROOT, MC_UI_TEXT, "Die Dateien des Schilds fehlen im Paket.", 0);
        for (;;) {
            mc_ui_event_t ev;
            if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
                return MC_OK;
            }
        }
    }
    build_name_page();
    if (s_badge.name[0]) {
        show_badge();
    } else {
        show_name_page();
    }
    for (;;) {
        mc_ui_event_t ev;
        if (mc_ui_next_event(&ev, MC_UI_WAIT_FOREVER) != MC_OK || ev.kind == MC_UI_EV_QUIT) {
            return MC_OK;
        }
        if (ev.kind == MC_UI_EV_TAP) {
            int x = (int)((uint32_t)ev.value >> 16), y = ev.value & 0xFFFF;
            if (s_mode == M_BADGE) {
                show_editor();
            } else if (s_mode == M_EDIT) {
                edit_tap(x, y);
            }
        } else if (s_mode == M_NAME && ((ev.kind == MC_UI_EV_CLICK && ev.id == s_ok) ||
                                        (ev.kind == MC_UI_EV_CHANGE && ev.id == s_input))) {
            take_name();
            show_editor();
        }
    }
}
