/* Button prompts. The game's text shows a Wii Remote button with a tag
 * (0x1A, its size, group 5, then the button) that draws a character of
 * its font: U+E040 + n, the Wii's button glyphs (power, the d-pad, A, B,
 * HOME, +, -, 1, 2). Here those glyphs are redrawn, in the font itself,
 * as icons of what the player has bound to each button, on the keyboard
 * and mouse or the controller, whichever was used last (host_input.h);
 * a button with no icon keeps the game's glyph. They are redrawn when the
 * font is loaded and whenever the bindings or the device change; text
 * drawn after that shows them.
 *
 * A font (RFNT) is a header and blocks; its glyphs are cells of 4-bit
 * sheets (TGLP: cell size, baseline, sheet layout, and once loaded a
 * pointer to the sheets), found through its character maps (CMAP). */
#include <stdlib.h>
#include <string.h>

#include "hle.h"
#include "host_input.h"

int (*g_host_prompt_icon)(uint32_t button, int layer, uint8_t* coverage, int w, int h);
uint32_t (*g_host_prompt_generation)(void);
int (*g_host_touch_last)(void);

#define FIRST_ICON 0xE041 /* the d-pad; then A, B, HOME, +, -, 1, 2 */
#define ICONS 8
static const uint32_t kButton[ICONS] = {
    HOST_PAD_SCREEN_UP, HOST_PAD_A, HOST_PAD_B, HOST_PAD_HOME, HOST_PAD_PLUS, HOST_PAD_MINUS, HOST_PAD_1, HOST_PAD_2,
};

#define MAX_FONTS 4
#define MAX_CELL (64 * 64)

typedef struct {
    uint32_t font, sheets;
    int cw, ch, baseline, sheetSize, perRow, perSheet, sheetWidth, fmt;
    int glyph[ICONS];          /* glyph index, or -1 */
    int width[ICONS];          /* how much of its cell is drawn, from the left */
    uint8_t* original[ICONS];  /* the game's pixels, 0-15 per pixel, cw x ch */
} Font;

static Font sFonts[MAX_FONTS];
static int sFontCount;
static uint32_t sGeneration = 0xFFFFFFFFu;
/* The glyphs' layer (host_input.h's LAYER_*): the minigames' in their
 * lobbies and the minigames themselves, where the instructions are; the
 * park's elsewhere (dialogue, signs). */
static int sGlyphLayer;
static int sInMenu; /* hle_in_menu as the pictures were last drawn */

/* A pixel of a 4-bit (I4) sheet: 8x8 tiles of 32 bytes, row by row. */
static uint32_t i4_byte(const Font* f, int sheet, int x, int y) {
    int tiles = f->sheetWidth / 8;
    return f->sheets + (uint32_t)sheet * f->sheetSize + (uint32_t)(((y / 8) * tiles + x / 8) * 32 + (y % 8) * 4 + (x % 8) / 2);
}

static int get_px(const Font* f, int sheet, int x, int y) {
    uint8_t b = LD8(i4_byte(f, sheet, x, y));
    return x % 2 ? b & 15 : b >> 4;
}

static void set_px(const Font* f, int sheet, int x, int y, int v) {
    uint32_t a = i4_byte(f, sheet, x, y);
    uint8_t b = LD8(a);
    ST8(a, (uint8_t)(x % 2 ? (b & 0xF0) | v : (b & 0x0F) | (v << 4)));
}

/* Where a glyph's cell is: its sheet and top-left pixel. */
static void cell_of(const Font* f, int glyph, int* sheet, int* x0, int* y0) {
    int k = glyph % f->perSheet;
    *sheet = glyph / f->perSheet;
    *x0 = (k % f->perRow) * (f->cw + 1);
    *y0 = (k / f->perRow) * (f->ch + 1);
}

/* The glyph a character maps to in font data at base (block by block). */
static int glyph_of(uint32_t base, uint32_t size, uint16_t code) {
    uint32_t pos = base + LD16(base + 0xC), end = base + size;
    while (pos + 8 <= end) {
        uint32_t blockSize = LD32(pos + 4);
        if (LD32(pos) == 0x434D4150) { /* CMAP */
            uint16_t lo = LD16(pos + 8), hi = LD16(pos + 10), method = LD16(pos + 12);
            if (code >= lo && code <= hi) {
                if (method == 0) return LD16(pos + 0x14) + (code - lo); /* direct */
                if (method == 1) return (int16_t)LD16(pos + 0x14 + 2 * (code - lo)) == -1 ? -1 : LD16(pos + 0x14 + 2 * (code - lo));
                if (method == 2) { /* scan */
                    int n = LD16(pos + 0x14), i;
                    for (i = 0; i < n; i++) {
                        if (LD16(pos + 0x16 + 4 * i) == code) return LD16(pos + 0x18 + 4 * i);
                    }
                }
            }
        }
        if (blockSize < 8) break;
        pos += blockSize;
    }
    return -1;
}

static void draw_icons(Font* f) {
    static uint8_t cov[MAX_CELL];
    int i, x, y;
    for (i = 0; i < ICONS; i++) {
        int sheet, x0, y0, s, ox, oy, drew = 0;
        if (f->glyph[i] < 0) continue;
        cell_of(f, f->glyph[i], &sheet, &x0, &y0);
        if (!f->original[i]) {
            f->original[i] = (uint8_t*)malloc((size_t)f->cw * f->ch);
            for (y = 0; y < f->ch; y++) {
                for (x = 0; x < f->cw; x++) f->original[i][y * f->cw + x] = (uint8_t)get_px(f, sheet, x0 + x, y0 + y);
            }
        }
        /* Square, up to the baseline, as the Wii's glyphs sit, and within
         * the part of the cell that's drawn (its glyph width, 35 of 40
         * columns in the game's font): wide icons, like the space bar's,
         * would lose their right edge past it. */
        s = f->baseline < f->width[i] ? f->baseline : f->width[i];
        s -= 2;
        ox = (f->width[i] - s) / 2;
        oy = f->baseline - s - 1;
        if (oy < 0) oy = 0;
        if (s > 0 && s * s <= MAX_CELL && g_host_prompt_icon) drew = g_host_prompt_icon(kButton[i], sGlyphLayer, cov, s, s);
        for (y = 0; y < f->ch; y++) {
            for (x = 0; x < f->cw; x++) {
                int v = f->original[i][y * f->cw + x];
                if (drew) {
                    int ix = x - ox, iy = y - oy;
                    v = ix >= 0 && iy >= 0 && ix < s && iy < s ? (cov[iy * s + ix] * 15 + 127) / 255 : 0;
                }
                set_px(f, sheet, x0 + x, y0 + y, v);
            }
        }
    }
}

/* ------------------------------------------------------------------------ */
/* The game's text font, for menus drawn over the picture (menu_win32.c):
 * the first font loaded with the button glyphs, the one messages use. */

/* A glyph's widths (CWDH): where its pixels start, how many columns of its
 * cell are drawn, and how far the pen moves; 0 if it has none. */
static int glyph_widths(const Font* f, int glyph, int* left, int* width, int* advance) {
    uint32_t size = LD32(f->font + 8), pos;
    for (pos = f->font + LD16(f->font + 0xC); pos + 8 <= f->font + size; pos += LD32(pos + 4)) {
        if (LD32(pos + 4) < 8) break;
        if (LD32(pos) == 0x43574448) { /* CWDH */
            int first = LD16(pos + 8), last = LD16(pos + 10);
            if (glyph >= first && glyph <= last) {
                uint32_t e = pos + 0x10 + 3 * (uint32_t)(glyph - first);
                *left = (int8_t)LD8(e);
                *width = LD8(e + 1);
                *advance = LD8(e + 2);
                return 1;
            }
        }
    }
    return 0;
}

int hle_font_metrics(int* cellW, int* cellH, int* baseline) {
    if (!sFontCount) return 0;
    *cellW = sFonts[0].cw;
    *cellH = sFonts[0].ch;
    *baseline = sFonts[0].baseline;
    return 1;
}

int hle_font_glyph(uint16_t code, uint8_t* cov, int* left, int* advance) {
    const Font* f = &sFonts[0];
    int glyph, sheet, x0, y0, x, y, width;
    if (!sFontCount || (glyph = glyph_of(f->font, LD32(f->font + 8), code)) < 0 ||
        !glyph_widths(f, glyph, left, &width, advance))
        return 0;
    cell_of(f, glyph, &sheet, &x0, &y0);
    for (y = 0; y < f->ch; y++) {
        for (x = 0; x < f->cw; x++) cov[y * f->cw + x] = (uint8_t)(get_px(f, sheet, x0 + x, y0 + y) * 17);
    }
    return 1;
}

/* ------------------------------------------------------------------------ */
/* Buttons in pictures. The menus' button bar ("+ Skip", "1 Back", "2
 * Next") draws its buttons from a texture named KeyButton (256x256, 8-bit
 * colour indices into RGB5A3 colours) in each menu's model (lobbies, start
 * menu, pause, photos); the bubble over Pikachu's head ("2 Talk", "2 Pick
 * Up", "2 Check") from FukidashiMini (256x128) in the field menu's. Each
 * button there is redrawn as the icon for what is bound to it, in the
 * colours the texture has: a white key, outlined in the button's own
 * colour (the bar's, a coloured ring) or dark grey (the bubble's, all
 * greys), with a white edge, as the words beside it are drawn. */

#define MAX_COLOURS 256
#define MAX_PICTURES 8
#define EDGE 2 /* the white edge around an icon */

typedef struct {
    int x0, y0, x1, y1; /* inclusive */
    uint32_t button;
} Spot;

static const Spot kBarSpots[] = {
    {2, 2, 38, 37, HOST_PAD_1},       {2, 42, 38, 77, HOST_PAD_2},      {1, 82, 37, 117, HOST_PAD_PLUS},
    {1, 122, 37, 157, HOST_PAD_MINUS}, {3, 164, 36, 195, HOST_PAD_B},   {2, 202, 37, 237, HOST_PAD_A},
    {42, 202, 77, 237, HOST_PAD_SCREEN_UP}, /* the d-pad */
};
static const Spot kBubbleSpots[] = {
    {10, 39, 36, 67, HOST_PAD_2}, {18, 69, 44, 97, HOST_PAD_2}, {9, 99, 35, 127, HOST_PAD_2}, /* with their glow */
};

static const struct Kind {
    const char* name;
    int w, h;
    const Spot* spots;
    int spotCount;
    uint32_t line; /* the key's outline, 0xRRGGBB, or ~0u for the button's colour */
    int layer;     /* whose buttons it shows (LAYER_*): the menus' (the bar, the title), the park's (talk) */
} kKinds[] = {
    {"", 0, 0, NULL, 0, 0, 0}, /* its pictures aren't mapped yet: glyphs only */
};
#define KINDS ((int)(sizeof(kKinds) / sizeof(kKinds[0])))

typedef struct {
    const struct Kind* kind;
    uint32_t tex, image;
    int colours;
    uint8_t rgba[MAX_COLOURS][4];
    uint8_t* original; /* the game's indices, w x h */
} Picture;

static Picture sPictures[MAX_PICTURES];
static int sPictureCount;

/* A texel of an 8-bit (CI8) texture w wide: 8x4 tiles of 32 bytes, row by
 * row (the last of a row part blank if w is not a multiple of 8). */
static uint32_t ci8_byte(uint32_t image, int w, int x, int y) {
    return image + (uint32_t)(((y / 4) * ((w + 7) / 8) + x / 8) * 32 + (y % 4) * 8 + x % 8);
}

static int name_is(uint32_t at, const char* s) {
    for (; *s; s++, at++) {
        if (LD8(at) != (uint8_t)*s) return 0;
    }
    return LD8(at) == 0;
}

/* Which kind of picture the TEX0 at tex is, if any (its memory may have
 * been freed and reused since). */
static const struct Kind* kind_of(uint32_t tex) {
    int i;
    if (LD32(tex) != 0x54455830 || LD32(tex + 0x20) != 9) return NULL; /* TEX0, CI8 */
    for (i = 0; i < KINDS; i++) {
        if (name_is(tex + LD32(tex + 0x14), kKinds[i].name) && LD16(tex + 0x1C) == kKinds[i].w &&
            LD16(tex + 0x1E) == kKinds[i].h)
            return &kKinds[i];
    }
    return NULL;
}

/* The colour nearest r g b a, weighing its colour by how opaque it is. */
static int nearest(const Picture* b, int r, int g, int bl, int a) {
    int i, best = 0;
    long bestD = -1;
    for (i = 0; i < b->colours; i++) {
        const uint8_t* p = b->rgba[i];
        long da = (long)(p[3] - a) * 2, dr = p[0] - r, dg = p[1] - g, db = p[2] - bl;
        long d = da * da + (dr * dr + dg * dg + db * db) * (a + p[3]) / 510;
        if (bestD < 0 || d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

static void draw_spot(Picture* b, const Spot* spot) {
    enum { MAX_BOX = 40 };
    static uint8_t cov[MAX_BOX * MAX_BOX], inside[MAX_BOX * MAX_BOX];
    static int stack[MAX_BOX * MAX_BOX];
    int W = b->kind->w, x0 = spot->x0, y0 = spot->y0;
    int w = spot->x1 - x0 + 1, h = spot->y1 - y0 + 1;
    int s = (w < h ? w : h) - 2 * EDGE, ox = (w - s) / 2, oy = (h - s) / 2;
    int x, y, i, n = 0, transparent, count[MAX_COLOURS] = {0};
    uint8_t line[3];
    if (s <= 0 || w > MAX_BOX || h > MAX_BOX) return;
    /* On the keyboard the d-pad would be four keys too small to read here:
     * the game's cross, which says "directions" as well, stays. (The
     * generation's low bit: the controller was used last.) */
    if (!g_host_prompt_icon || (spot->button == HOST_PAD_SCREEN_UP && !(sGeneration & 1)) ||
        !g_host_prompt_icon(spot->button, b->kind->layer, cov, s, s)) {
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) ST8(ci8_byte(b->image, W, x0 + x, y0 + y), b->original[(y0 + y) * W + x0 + x]);
        }
        return;
    }
    if (b->kind->line != ~0u) {
        line[0] = (uint8_t)(b->kind->line >> 16);
        line[1] = (uint8_t)(b->kind->line >> 8);
        line[2] = (uint8_t)b->kind->line;
    } else {
        /* The ring's colour: the commonest strong one, opaque, in the game's button. */
        int ring = -1;
        for (y = 0; y < h; y++) {
            for (x = 0; x < w; x++) count[b->original[(y0 + y) * W + x0 + x]]++;
        }
        for (i = 0; i < b->colours; i++) {
            const uint8_t* p = b->rgba[i];
            int hi = p[0] > p[1] ? (p[0] > p[2] ? p[0] : p[2]) : (p[1] > p[2] ? p[1] : p[2]);
            int lo = p[0] < p[1] ? (p[0] < p[2] ? p[0] : p[2]) : (p[1] < p[2] ? p[1] : p[2]);
            if (p[3] == 255 && hi - lo > 100 && (ring < 0 || count[i] > count[ring])) ring = i;
        }
        if (ring < 0) return;
        memcpy(line, b->rgba[ring], 3);
    }
    transparent = nearest(b, 0, 0, 0, 0);
    /* Inside the key: what can't be reached from the box's edge without
     * crossing its outline. */
    memset(inside, 1, (size_t)s * s);
    for (i = 0; i < s * s; i++) {
        x = i % s;
        y = i / s;
        if ((x == 0 || y == 0 || x == s - 1 || y == s - 1) && cov[i] < 128) {
            inside[i] = 0;
            stack[n++] = i;
        }
    }
    while (n) {
        static const int kStep[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int at = stack[--n], d;
        for (d = 0; d < 4; d++) {
            int nx = at % s + kStep[d][0], ny = at / s + kStep[d][1], j = ny * s + nx;
            if (nx < 0 || ny < 0 || nx >= s || ny >= s || !inside[j] || cov[j] >= 128) continue;
            inside[j] = 0;
            stack[n++] = j;
        }
    }
    for (y = 0; y < h; y++) {
        for (x = 0; x < w; x++) {
            int ix = x - ox, iy = y - oy, ink = 0, white = 0, dx, dy, r, g, bl, a;
            if (ix >= 0 && iy >= 0 && ix < s && iy < s) {
                ink = cov[iy * s + ix];
                if (inside[iy * s + ix]) white = 255;
            }
            /* The edge: the key, grown by EDGE. */
            for (dy = -EDGE; dy <= EDGE; dy++) {
                for (dx = -EDGE; dx <= EDGE; dx++) {
                    int jx = ix + dx, jy = iy + dy, v;
                    if (dx * dx + dy * dy > EDGE * EDGE + 1 || jx < 0 || jy < 0 || jx >= s || jy >= s) continue;
                    v = inside[jy * s + jx] ? 255 : cov[jy * s + jx];
                    if (v > white) white = v;
                }
            }
            /* Solid or clear: the bar's part-clear colours are the ring's,
             * which would fringe the white edge. */
            a = ink > white ? ink : white;
            a = a >= 96 ? 255 : 0;
            r = (255 * (255 - ink) + line[0] * ink) / 255;
            g = (255 * (255 - ink) + line[1] * ink) / 255;
            bl = (255 * (255 - ink) + line[2] * ink) / 255;
            ST8(ci8_byte(b->image, W, x0 + x, y0 + y), (uint8_t)(a ? nearest(b, r, g, bl, a) : transparent));
        }
    }
}

static void draw_pictures(void) {
    int i, k;
    for (i = 0; i < sPictureCount; i++) {
        Picture* b = &sPictures[i];
        if (kind_of(b->tex) != b->kind) { /* gone */
            free(b->original);
            sPictures[i--] = sPictures[--sPictureCount];
            continue;
        }
        for (k = 0; k < b->kind->spotCount; k++) draw_spot(b, &b->kind->spots[k]);
    }
}

/* void ResTex::Init(): a texture of a model file (TEX0), as the file is
 * set up after loading. */
void F_ResTex_Init(ppc_t* c) {
    uint32_t tex = c->r[3] ? LD32(c->r[3]) : 0, file, size, pos, plt = 0, pal;
    const struct Kind* kind;
    Picture* b;
    int i, x, y;
    F_ResTex_Init_orig(c);
    if (tex) hle_pause_texture(tex);
    if (!tex || !(kind = kind_of(tex))) return;
    for (i = 0; i < sPictureCount; i++) {
        if (sPictures[i].tex == tex) break;
    }
    if (i == sPictureCount) {
        /* Its colours: the PLT0 of the same name, in the same file. */
        file = tex + LD32(tex + 0xC);
        if (LD32(file) != 0x62726573) return; /* bres */
        size = LD32(file + 8);
        for (pos = file; pos + 0x20 <= file + size; pos += 4) {
            if (LD32(pos) == 0x504C5430 && name_is(pos + LD32(pos + 0x14), kind->name)) { /* PLT0 */
                plt = pos;
                break;
            }
        }
        if (!plt || LD32(plt + 0x18) != 2 || sPictureCount == MAX_PICTURES) return;
        b = &sPictures[sPictureCount];
        b->original = (uint8_t*)malloc((size_t)kind->w * kind->h);
        if (!b->original) return;
        b->kind = kind;
        b->tex = tex;
        b->image = tex + LD32(tex + 0x10);
        b->colours = LD16(plt + 0x1C) < MAX_COLOURS ? LD16(plt + 0x1C) : MAX_COLOURS;
        pal = plt + LD32(plt + 0x10);
        for (x = 0; x < b->colours; x++) {
            uint16_t v = LD16(pal + 2 * x);
            uint8_t* p = b->rgba[x];
            if (v & 0x8000) {
                p[0] = (uint8_t)((v >> 10 & 31) * 255 / 31);
                p[1] = (uint8_t)((v >> 5 & 31) * 255 / 31);
                p[2] = (uint8_t)((v & 31) * 255 / 31);
                p[3] = 255;
            } else {
                p[0] = (uint8_t)((v >> 8 & 15) * 17);
                p[1] = (uint8_t)((v >> 4 & 15) * 17);
                p[2] = (uint8_t)((v & 15) * 17);
                p[3] = (uint8_t)((v >> 12 & 7) * 255 / 7);
            }
        }
        sPictureCount++;
        HLE_LOG("prompts: %s texture %08X", kind->name, tex);
    }
    /* Loaded again (or for the first time): as the game has it. */
    b = &sPictures[i];
    for (y = 0; y < kind->h; y++) {
        for (x = 0; x < kind->w; x++) b->original[y * kind->w + x] = LD8(ci8_byte(b->image, kind->w, x, y));
    }
    sGeneration = 0xFFFFFFFFu; /* draw it */
}

/* ------------------------------------------------------------------------ */
/* Pictures in layouts' textures (TPL), with a button drawn on them: the
 * field's action bubble (MenuField.dac, ActionWin.tpl: "Talk", "Search" and
 * so on, over a 2 in a grey disc). A controller's button: the disc keeps
 * its ring; inside it the 2 is wiped and the icon for what is bound to the
 * button drawn in the ring's dark grey. A key: the ring wiped too, and the
 * key drawn larger on the bubble's white. And the title's "Please Press"
 * (MenuStartMenu.dac, StartButtonTwo.tpl), its 2 in a shaded grey disc on
 * nothing: a controller's button is drawn in the disc, over its shading;
 * a key, the disc wiped, white with a grey edge like the words. Found as
 * the game binds the TPL (TPLBind), by its size and format; its CI8
 * colours from its palette. */

/* And the menus' button pictures (MenuCommon.dac, KeyButtonOne.tpl and the
 * rest, 32x32): a Wii button each, light grey with its sign in dark grey,
 * drawn over an outline of its own (KeyButtonWaku.tpl, a dark ring, and
 * KeyButtonBWaku.tpl for B's shape). The guide lines under the menus and
 * the attractions' lobbies ("1 Back", "2 OK") and the photo mode's ("-
 * Take a Photo", "B Look Around", "1 Back") are drawn from them. Each is
 * redrawn as the icon for what is bound to its button, light where the
 * icon is enclosed, its lines dark grey and a dark rim around it, as the
 * game's own; the outline under it wiped, as the rim takes its place.
 * Being 32x32 like many others, they are known by their pixels. */

/* And the A in a disc that the game shows whatever A is bound to: in a
 * battle, to call a friend in (MenuField.dac, HpGaugeParts10.tpl: a white
 * disc in a soft dark ring), and in the attractions, to throw a bomb away
 * and the like (MenuAttraction.dac, AtAButton00.tpl: a see-through grey
 * disc, shaded, in a dark ring). The A wiped to the disc's colour, the
 * rest of the disc as it is, and the icon for what is bound to A drawn in
 * the A's grey: a controller's button across the disc, a key smaller, to
 * fit inside it. Known by their pixels. */
enum { TPL_BUBBLE, TPL_TITLE, TPL_KEY, TPL_KEY_OUTLINE, TPL_DISC };

typedef struct {
    int w, h, colours;   /* the texture: CI8, this many RGB5A3 colours */
    int cx, cy, r;       /* the disc inside the ring: centre and radius */
    int ring;            /* the ring's outer radius */
    int kx, kw, kh;      /* the box a key is drawn in: its centre's x (cy its y), size */
    uint32_t button, ink, fill; /* 0xRRGGBB (TPL_DISC's fill 0xAARRGGBB) */
    int style;           /* TPL_* */
    uint32_t pixels;     /* for the KeyButton pictures, their pixels' FNV-1a hash (as on the disc) */
} TplKind;

static const TplKind kTplKinds[] = {
    {110, 71, 80, 54, 23, 7, 11, 54, 22, 16, HOST_PAD_2, 0x505050, 0xE8E8E8, TPL_BUBBLE}, /* ActionWin.tpl */
    {290, 34, 64, 258, 17, 13, 17, 265, 42, 26, HOST_PAD_2, 0x383838, 0, TPL_TITLE},       /* StartButtonTwo.tpl */
    {32, 32, 32, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_1, 0x303030, 0xE8E8E8, TPL_KEY, 0xD6243997u},     /* KeyButtonOne.tpl */
    {32, 32, 32, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_2, 0x303030, 0xE8E8E8, TPL_KEY, 0xCEFA5504u},     /* KeyButtonTwo.tpl */
    {32, 32, 32, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_B, 0x303030, 0xE8E8E8, TPL_KEY, 0x655C46A8u},     /* KeyButtonB.tpl */
    {32, 32, 32, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_PLUS, 0x303030, 0xE8E8E8, TPL_KEY, 0x6986A145u},  /* KeyButtonPlus.tpl */
    {32, 32, 32, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_MINUS, 0x303030, 0xE8E8E8, TPL_KEY, 0x8F1F1DABu}, /* KeyButtonMinus.tpl */
    /* The outlines: under 1, 2, + and -, and under B. */
    {32, 32, 16, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_1 | HOST_PAD_2 | HOST_PAD_PLUS | HOST_PAD_MINUS, 0, 0, TPL_KEY_OUTLINE,
     0xA9144A41u}, /* KeyButtonWaku.tpl */
    {32, 32, 16, 16, 16, 0, 0, 0, 0, 0, HOST_PAD_B, 0, 0, TPL_KEY_OUTLINE, 0x42519545u}, /* KeyButtonBWaku.tpl */
    /* The A in a disc: in battles, and in the attractions. */
    {54, 54, 32, 27, 27, 21, 24, 0, 0, 0, HOST_PAD_A, 0x313131, 0xFFFFFFFFu, TPL_DISC, 0x031476E2u}, /* HpGaugeParts10.tpl */
    {57, 56, 80, 29, 28, 23, 28, 0, 0, 0, HOST_PAD_A, 0x626262, 0xB6E4E4E4u, TPL_DISC, 0xB1C0EC22u}, /* AtAButton00.tpl */
};
#define TPL_KINDS ((int)(sizeof(kTplKinds) / sizeof(kTplKinds[0])))
#define MAX_TPLS 16

typedef struct {
    const TplKind* kind; /* own, below */
    TplKind own;         /* the kind, its disc where this one has it */
    uint32_t tpl, header, image;
    uint8_t rgba[MAX_COLOURS][4];
    uint8_t* original;
} TplPicture;

static TplPicture sTpls[MAX_TPLS];
static int sTplCount;

static int tpl_nearest(const TplPicture* t, int r, int g, int b) {
    int i, best = 0;
    long bestD = -1;
    for (i = 0; i < t->kind->colours; i++) {
        const uint8_t* p = t->rgba[i];
        long dr = p[0] - r, dg = p[1] - g, db = p[2] - b, d;
        if (p[3] < 250) continue; /* opaque ones only */
        d = dr * dr + dg * dg + db * db;
        if (bestD < 0 || d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

/* Whether the picture is still where it was (its memory may have been
 * freed and reused since). */
static int tpl_here(const TplPicture* t) {
    return LD32(t->tpl) == 0x0020AF30 && LD32(t->tpl + 4) == 1 && LD32(LD32(t->tpl + 8)) == t->header &&
           LD32(t->header + 8) == t->image;
}

/* The colour nearest r, g, b at alpha a, of all of them. */
static int tpl_nearest_alpha(const TplPicture* t, int r, int g, int b, int a) {
    int i, best = 0;
    long bestD = -1;
    for (i = 0; i < t->kind->colours; i++) {
        const uint8_t* p = t->rgba[i];
        long dr = p[0] - r, dg = p[1] - g, db = p[2] - b, da = p[3] - a, d;
        d = (dr * dr + dg * dg + db * db) * (p[3] + a) / 510 + 4 * da * da; /* colour counts as much as it shows */
        if (bestD < 0 || d < bestD) {
            bestD = d;
            best = i;
        }
    }
    return best;
}

/* The title's: a controller's button in the disc, drawn over its shading
 * (the 2's dark pixels taken for the shading of their row, beside it); a
 * key, the disc and the box wiped, the key white with a grey edge. */
static void draw_title_tpl(TplPicture* t, int key, const uint8_t* cov, int bw, int bh) {
    const TplKind* k = t->kind;
    int x0 = (key ? k->kx : k->cx) - bw / 2, y0 = k->cy - bh / 2, x, y;
    int left = k->cx - k->ring - 1, right = k->cx + k->ring, top = k->cy - k->ring - 1, bottom = k->cy + k->ring;
    int ir = (int)(k->ink >> 16 & 255), ig = (int)(k->ink >> 8 & 255), ib = (int)(k->ink & 255);
    if (key) {
        if (x0 < left) left = x0;
        if (x0 + bw > right) right = x0 + bw;
        if (y0 < top) top = y0;
        if (y0 + bh > bottom) bottom = y0 + bh;
    }
    if (left < 0) left = 0;
    if (top < 0) top = 0;
    if (right >= k->w) right = k->w - 1;
    if (bottom >= k->h) bottom = k->h - 1;
    for (y = top; y <= bottom; y++) {
        for (x = left; x <= right; x++) {
            int ix = x - x0, iy = y - y0, dx = 2 * x + 1 - 2 * k->cx, dy = 2 * y + 1 - 2 * k->cy;
            int a = ix >= 0 && iy >= 0 && ix < bw && iy < bh ? cov[iy * bw + ix] : 0;
            uint8_t px = t->original[y * k->w + x];
            if (key) {
                /* The icon's thin lines thickened to the words' strokes:
                 * white within a pixel of them, the grey edge within
                 * three. */
                int edge = 0, ex, ey, r, g, b, al;
                a = 0;
                for (ey = iy - 3; ey <= iy + 3; ey++) {
                    for (ex = ix - 3; ex <= ix + 3; ex++) {
                        int d2 = (ex - ix) * (ex - ix) + (ey - iy) * (ey - iy), v;
                        if (ex < 0 || ey < 0 || ex >= bw || ey >= bh || d2 > 9) continue;
                        v = cov[ey * bw + ex] * 2 > 255 ? 255 : cov[ey * bw + ex] * 2;
                        if (v > edge) edge = v;
                        if (d2 <= 1 && v > a) a = v;
                    }
                }
                r = g = b = (0x66 * (255 - a) + 255 * a) / 255;
                al = edge;
                px = (uint8_t)tpl_nearest_alpha(t, r, g, b, al);
            } else if (dx * dx + dy * dy <= 4 * k->r * k->r) {
                /* The 2 (in the disc's middle rows): darker than the
                 * shading beside it on its row. */
                const uint8_t *o = t->rgba[px], *s = t->rgba[t->original[y * k->w + k->cx - 7]];
                if (dy * dy <= 4 * (k->r - 3) * (k->r - 3) && o[0] + 12 < s[0]) o = s;
                px = (uint8_t)tpl_nearest(t, (o[0] * (255 - a) + ir * a) / 255, (o[1] * (255 - a) + ig * a) / 255,
                                          (o[2] * (255 - a) + ib * a) / 255);
            }
            ST8(ci8_byte(t->image, k->w, x, y), px);
        }
    }
}

/* Whose buttons the menus' button pictures show: the menus' in the menus
 * and lobbies (hle_in_menu, where those are what the buttons do), the
 * park's or the minigames' elsewhere (the photo mode), as the text. */
static int key_layer(void) { return hle_in_menu() ? 1 /* LAYER_MENUS */ : sGlyphLayer; }

static void restore_tpl(TplPicture* t) {
    int x, y;
    for (y = 0; y < t->kind->h; y++)
        for (x = 0; x < t->kind->w; x++) ST8(ci8_byte(t->image, t->kind->w, x, y), t->original[y * t->kind->w + x]);
}

/* A menu button picture (TPL_KEY) as the icon for what is bound to its
 * button: light inside it (what can't be reached from the edge without
 * crossing its lines), its lines dark grey, and a dark rim around both.
 * Returns 0, the game's button kept, if the button has no icon. */
static int draw_key_tpl(TplPicture* t) {
    /* LINE: the coverage that counts as a line, low: at this size the
     * icons' lines are thin, and the inside leaked out through them. */
    enum { SIZE = 32, RIM = 2, S = SIZE - 2 * RIM - 2, LINE = 48 };
    static uint8_t cov[S * S], inside[S * S];
    static int stack[S * S];
    const TplKind* k = t->kind;
    int x, y, i, n = 0, o = (SIZE - S) / 2;
    if (k->w != SIZE || k->h != SIZE || !g_host_prompt_icon || !g_host_prompt_icon(k->button, key_layer(), cov, S, S)) {
        restore_tpl(t);
        return 0;
    }
    memset(inside, 1, sizeof(inside));
    for (i = 0; i < S * S; i++) {
        x = i % S;
        y = i / S;
        if ((x == 0 || y == 0 || x == S - 1 || y == S - 1) && cov[i] < LINE) {
            inside[i] = 0;
            stack[n++] = i;
        }
    }
    while (n) {
        static const int kStep[4][2] = {{1, 0}, {-1, 0}, {0, 1}, {0, -1}};
        int at = stack[--n], d;
        for (d = 0; d < 4; d++) {
            int nx = at % S + kStep[d][0], ny = at / S + kStep[d][1], j = ny * S + nx;
            if (nx < 0 || ny < 0 || nx >= S || ny >= S || !inside[j] || cov[j] >= LINE) continue;
            inside[j] = 0;
            stack[n++] = j;
        }
    }
    for (y = 0; y < SIZE; y++) {
        for (x = 0; x < SIZE; x++) {
            int ix = x - o, iy = y - o, ink = 0, body = 0, rim = 0, dx, dy, r, g, b, a = 255;
            if (ix >= 0 && iy >= 0 && ix < S && iy < S) {
                ink = cov[iy * S + ix];
                body = inside[iy * S + ix] || ink >= LINE;
            }
            for (dy = -RIM; dy <= RIM && !body && !rim; dy++) {
                for (dx = -RIM; dx <= RIM && !rim; dx++) {
                    int jx = ix + dx, jy = iy + dy;
                    if (dx * dx + dy * dy > RIM * RIM + 1 || jx < 0 || jy < 0 || jx >= S || jy >= S) continue;
                    rim = inside[jy * S + jx] || cov[jy * S + jx] >= LINE;
                }
            }
            if (body || ink) {
                int fr = (int)(k->fill >> 16 & 255), fg = (int)(k->fill >> 8 & 255), fb = (int)(k->fill & 255);
                int ir = (int)(k->ink >> 16 & 255), ig = (int)(k->ink >> 8 & 255), ib = (int)(k->ink & 255);
                /* Open icons (a mouse's) have no inside: their lines alone, on the rim. */
                if (!body) fr = fg = fb = 0x20;
                r = (fr * (255 - ink) + ir * ink) / 255;
                g = (fg * (255 - ink) + ig * ink) / 255;
                b = (fb * (255 - ink) + ib * ink) / 255;
            } else if (rim) {
                r = g = b = 0x20;
            } else {
                r = g = b = a = 0;
            }
            ST8(ci8_byte(t->image, SIZE, x, y), (uint8_t)tpl_nearest_alpha(t, r, g, b, a));
        }
    }
    return 1;
}

/* A button's outline (TPL_KEY_OUTLINE), wiped while the buttons it is
 * under are drawn as icons, which have their own rim. */
static void draw_key_outline_tpl(TplPicture* t) {
    static const uint32_t kButtons[] = {HOST_PAD_1, HOST_PAD_2, HOST_PAD_PLUS, HOST_PAD_MINUS, HOST_PAD_B};
    uint8_t cov[8 * 8];
    int i, x, y, all = g_host_prompt_icon != NULL;
    for (i = 0; i < (int)(sizeof(kButtons) / sizeof(kButtons[0])) && all; i++) {
        if ((t->kind->button & kButtons[i]) && !g_host_prompt_icon(kButtons[i], key_layer(), cov, 8, 8)) all = 0;
    }
    if (!all) {
        restore_tpl(t);
        return;
    }
    for (y = 0; y < t->kind->h; y++)
        for (x = 0; x < t->kind->w; x++)
            ST8(ci8_byte(t->image, t->kind->w, x, y), (uint8_t)tpl_nearest_alpha(t, 0, 0, 0, 0));
}

/* The A in a disc (TPL_DISC) as the icon for what is bound to A; the
 * game's A back if it has none. */
static void draw_disc_tpl(TplPicture* t) {
    enum { MAX_S = 48 };
    static uint8_t cov[MAX_S * MAX_S];
    const TplKind* k = t->kind;
    /* A key (the keyboard used last) inside the disc, a controller's
     * button across it, as the game's A is. */
    int s = !(sGeneration & 1) ? k->r * 3 / 2 : 2 * k->r, x0 = k->cx - s / 2, y0 = k->cy - s / 2, x, y;
    int ir = (int)(k->ink >> 16 & 255), ig = (int)(k->ink >> 8 & 255), ib = (int)(k->ink & 255);
    int fa = (int)(k->fill >> 24 & 255), fr = (int)(k->fill >> 16 & 255), fg = (int)(k->fill >> 8 & 255),
        fb = (int)(k->fill & 255);
    if (s > MAX_S || !g_host_prompt_icon || !g_host_prompt_icon(k->button, sGlyphLayer, cov, s, s)) {
        restore_tpl(t);
        return;
    }
    for (y = k->cy - k->r - 1; y <= k->cy + k->r; y++) {
        for (x = k->cx - k->r - 1; x <= k->cx + k->r; x++) {
            int dx = 2 * x + 1 - 2 * k->cx, dy = 2 * y + 1 - 2 * k->cy, ix = x - x0, iy = y - y0, a;
            uint8_t px = t->original[y * k->w + x];
            const uint8_t* o = t->rgba[px];
            int r, g, b, al;
            if (x < 0 || y < 0 || x >= k->w || y >= k->h || dx * dx + dy * dy > 4 * k->r * k->r) continue;
            a = ix >= 0 && iy >= 0 && ix < s && iy < s ? cov[iy * s + ix] : 0;
            /* The A's pixels (and its soft edge), darker than the disc
             * ever is, are the disc's; the rest kept, with its shading. */
            if (o[0] < 0xC8) r = fr, g = fg, b = fb, al = fa;
            else r = o[0], g = o[1], b = o[2], al = o[3];
            r = (r * (255 - a) + ir * a) / 255;
            g = (g * (255 - a) + ig * a) / 255;
            b = (b * (255 - a) + ib * a) / 255;
            al = (al * (255 - a) + 255 * a) / 255;
            ST8(ci8_byte(t->image, k->w, x, y), (uint8_t)tpl_nearest_alpha(t, r, g, b, al));
        }
    }
}

static void draw_tpl(TplPicture* t) {
    enum { MAX_S = 48 };
    static uint8_t cov[MAX_S * MAX_S];
    const TplKind* k = t->kind;
    /* A key (the generation's low bit clear: the keyboard was used last)
     * is drawn as itself, on the bubble's white with the ring wiped: keys
     * like Space are wide, and a keycap in a circle looks out of place. A
     * controller's button stays in the disc, as the game draws its 2. */
    int key = !(sGeneration & 1), R = key ? k->ring : k->r;
    int bw = key ? k->kw : 2 * k->r, bh = key ? k->kh : 2 * k->r;
    int x0 = k->cx - bw / 2, y0 = k->cy - bh / 2, x, y, drew = 0;
    uint32_t bg = key ? 0xFFFFFFu : k->fill;
    int fr = (int)(bg >> 16 & 255), fg = (int)(bg >> 8 & 255), fb = (int)(bg & 255);
    int ir = (int)(k->ink >> 16 & 255), ig = (int)(k->ink >> 8 & 255), ib = (int)(k->ink & 255);
    if (k->style == TPL_KEY) {
        draw_key_tpl(t);
        return;
    }
    if (k->style == TPL_KEY_OUTLINE) {
        draw_key_outline_tpl(t);
        return;
    }
    if (k->style == TPL_DISC) {
        draw_disc_tpl(t);
        return;
    }
    if (bw > MAX_S || bh > MAX_S) return;
    /* The title's as the menus have them bound (LAYER_MENUS), the rest as the text is. */
    if (g_host_prompt_icon) drew = g_host_prompt_icon(k->button, k->style == TPL_TITLE ? 1 : sGlyphLayer, cov, bw, bh);
    if (k->style == TPL_TITLE) {
        /* Taken off while the screen's touched: its "Touch the screen"
         * there instead (input_android.c). */
        if (g_host_touch_last && g_host_touch_last()) {
            for (y = 0; y < k->h; y++)
                for (x = 0; x < k->w; x++) ST8(ci8_byte(t->image, k->w, x, y), (uint8_t)tpl_nearest_alpha(t, 0, 0, 0, 0));
        } else if (drew) {
            draw_title_tpl(t, key, cov, bw, bh);
        } else { /* the game's 2 back */
            for (y = 0; y < k->h; y++)
                for (x = 0; x < k->w; x++) ST8(ci8_byte(t->image, k->w, x, y), t->original[y * k->w + x]);
        }
        return;
    }
    for (y = k->cy - k->ring - 1; y <= k->cy + k->ring; y++) {
        for (x = k->cx - k->ring - 1; x <= k->cx + k->ring; x++) {
            int dx = 2 * x + 1 - 2 * k->cx, dy = 2 * y + 1 - 2 * k->cy;
            uint8_t px = t->original[y * k->w + x];
            if (drew && dx * dx + dy * dy <= 4 * R * R) { /* in the disc, or the ring for a key */
                int ix = x - x0, iy = y - y0, a = ix >= 0 && iy >= 0 && ix < bw && iy < bh ? cov[iy * bw + ix] : 0;
                px = (uint8_t)tpl_nearest(t, (fr * (255 - a) + ir * a) / 255, (fg * (255 - a) + ig * a) / 255,
                                          (fb * (255 - a) + ib * a) / 255);
            }
            ST8(ci8_byte(t->image, k->w, x, y), px);
        }
    }
}

static void draw_tpls(void) {
    int i;
    for (i = 0; i < sTplCount; i++) {
        if (!tpl_here(&sTpls[i])) {
            free(sTpls[i].original);
            sTpls[i] = sTpls[--sTplCount];
            sTpls[i].kind = &sTpls[i].own;
            i--;
            continue;
        }
        draw_tpl(&sTpls[i]);
    }
}

/* void TPLBind(TPLPalette*): a TPL, its offsets made pointers. */
void F_TPLBind(ppc_t* c) {
    uint32_t tpl = c->r[3], header, pal, data;
    const TplKind* k = NULL;
    TplPicture* t;
    int i, x, y;
    F_TPLBind_orig(c);
    if (!tpl || LD32(tpl) != 0x0020AF30 || LD32(tpl + 4) != 1) return;
    header = LD32(LD32(tpl + 8));
    pal = LD32(LD32(tpl + 8) + 4);
    if (!header || !pal || LD32(header + 4) != 9 || LD32(pal + 4) != 2) return; /* CI8, RGB5A3 */
    for (i = 0; i < TPL_KINDS && !k; i++) {
        if (LD16(header + 2) == kTplKinds[i].w && LD16(header) == kTplKinds[i].h && LD16(pal) == kTplKinds[i].colours) {
            if (kTplKinds[i].pixels) { /* known by its pixels (as on the disc: not yet drawn over) */
                uint32_t h = 0x811C9DC5u, image = LD32(header + 8), at;
                for (at = image; at < image + (uint32_t)(kTplKinds[i].w * kTplKinds[i].h); at++) h = (h ^ LD8(at)) * 0x01000193u;
                if (h != kTplKinds[i].pixels) continue;
            }
            k = &kTplKinds[i];
        }
    }
    if (!k) return;
    for (i = 0; i < sTplCount && sTpls[i].tpl != tpl; i++) {}
    if (i == sTplCount) {
        if (sTplCount == MAX_TPLS) return;
        t = &sTpls[sTplCount];
        if (!(t->original = (uint8_t*)malloc((size_t)k->w * k->h))) return;
        sTplCount++;
    }
    t = &sTpls[i];
    t->own = *k;
    t->kind = &t->own;
    t->tpl = tpl;
    t->header = header;
    t->image = LD32(header + 8);
    data = LD32(pal + 8);
    for (x = 0; x < k->colours; x++) {
        uint16_t v = LD16(data + 2 * x);
        uint8_t* p = t->rgba[x];
        if (v & 0x8000) {
            p[0] = (uint8_t)((v >> 10 & 31) * 255 / 31);
            p[1] = (uint8_t)((v >> 5 & 31) * 255 / 31);
            p[2] = (uint8_t)((v & 31) * 255 / 31);
            p[3] = 255;
        } else {
            p[0] = (uint8_t)((v >> 8 & 15) * 17);
            p[1] = (uint8_t)((v >> 4 & 15) * 17);
            p[2] = (uint8_t)((v & 15) * 17);
            p[3] = (uint8_t)((v >> 12 & 7) * 255 / 7);
        }
    }
    for (y = 0; y < k->h; y++) {
        for (x = 0; x < k->w; x++) t->original[y * k->w + x] = LD8(ci8_byte(t->image, k->w, x, y));
    }
    if (k->style == TPL_TITLE) {
        /* Where the disc is depends on the language: after the words in
         * English and the European languages (further left, the shorter
         * the words), before them in Japanese ("2 ボタンを おしてね"). Its
         * ring is the picture's only near-black: the disc spans the first
         * to the last near-black pixel of its middle row. The key goes as
         * far right of its centre as on the English, into the space after
         * the words; with the words after the disc, over the disc, as far
         * left as it fits. */
        const uint8_t* row = t->original + k->cy * k->w;
        int first = -1, last = -1;
        for (x = 0; x < k->w; x++) {
            const uint8_t* c = t->rgba[row[x]];
            if (c[3] > 200 && c[0] < 0x50 && c[1] < 0x50 && c[2] < 0x50) {
                if (first < 0) first = x;
                last = x;
            }
        }
        if (first >= 0 && last - first >= 2 * k->ring - 4 && last - first <= 2 * k->ring + 2) {
            t->own.cx = (first + last + 1) / 2;
            if (t->own.cx > k->w / 2) t->own.kx = t->own.cx + (k->kx - k->cx);
            else t->own.kx = t->own.cx > k->kw / 2 ? t->own.cx : k->kw / 2;
        }
    }
    HLE_LOG("prompts: layout texture %08X", tpl);
    sGeneration = 0xFFFFFFFFu; /* draw it */
}

/* Redraws the glyphs and the pictures if what they should show has changed.
 * Called on each report of the remote (hle_wpad.c). */
void hle_prompts_update(void) {
    uint32_t gen;
    int i;
    if ((!sFontCount && !sPictureCount && !sTplCount) || !g_host_prompt_generation) return;
    gen = g_host_prompt_generation();
    if (gen == sGeneration && hle_minigame_text() * 2 == sGlyphLayer && hle_in_menu() == sInMenu) return;
    sGeneration = gen;
    sInMenu = hle_in_menu(); /* the menus' button pictures change with it (key_layer) */
    sGlyphLayer = hle_minigame_text() * 2; /* LAYER_GAMES, or LAYER_PARK */
    for (i = 0; i < sFontCount; i++) draw_icons(&sFonts[i]);
    draw_pictures();
    draw_tpls();
}

/* void ResFontBase::SetResourceBuffer(void* font, FontInformation*): a
 * font, loaded and its offsets made pointers. */
void F_ResFontBase_SetResourceBuffer(ppc_t* c) {
    uint32_t base = c->r[4], size, pos, image;
    Font* f;
    int i, have = 0;
    F_ResFontBase_SetResourceBuffer_orig(c);
    /* RFNT, or RFNU once unpacked (its offsets made pointers). */
    if (!base || (LD32(base) != 0x52464E54 && LD32(base) != 0x52464E55)) return;
    for (i = 0; i < sFontCount; i++) {
        if (sFonts[i].font == base) return;
    }
    if (sFontCount == MAX_FONTS) return;
    size = LD32(base + 8);
    for (pos = base + LD16(base + 0xC); pos + 8 <= base + size && LD32(pos) != 0x54474C50; pos += LD32(pos + 4)) { /* TGLP */
        if (LD32(pos + 4) < 8) return;
    }
    if (pos + 0x20 > base + size) return;
    f = &sFonts[sFontCount];
    memset(f, 0, sizeof(*f));
    f->font = base;
    f->cw = LD8(pos + 8);
    f->ch = LD8(pos + 9);
    f->baseline = (int8_t)LD8(pos + 10);
    f->sheetSize = (int)LD32(pos + 12);
    f->fmt = LD16(pos + 18);
    f->perRow = LD16(pos + 20);
    f->perSheet = LD16(pos + 20) * LD16(pos + 22);
    f->sheetWidth = LD16(pos + 24);
    image = LD32(pos + 28);
    f->sheets = image >= 0x80000000u ? image : base + image;
    if (f->fmt != 0 || f->cw * f->ch > MAX_CELL || !f->perSheet) return; /* I4 only */
    for (i = 0; i < ICONS; i++) {
        int left, width, advance;
        f->glyph[i] = glyph_of(base, size, (uint16_t)(FIRST_ICON + i));
        f->width[i] = f->cw;
        if (f->glyph[i] >= 0) {
            have = 1;
            if (glyph_widths(f, f->glyph[i], &left, &width, &advance) && width > 0 && width < f->cw)
                f->width[i] = width;
        }
    }
    if (!have) return;
    sFontCount++;
    HLE_LOG("prompts: font %08X, cells %dx%d, button glyphs from %d", base, f->cw, f->ch, f->glyph[0]);
    sGeneration = 0xFFFFFFFFu; /* draw them */
}
