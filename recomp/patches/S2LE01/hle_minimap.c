/* The minimap, for a second screen to show (vk_backend.c).
 *
 * The HUD (fn_80142EC0) draws its layouts with fn_8013CAC0, most of them
 * from 0x801431C8: the minimap's (MnFdMap: the map, its marks and frame)
 * and others, the text boxes (MnFdMessage) among them. The minimap's draws
 * are marked in the FIFO, a write to CP register 0xF0 (one the GPU has
 * not) before and after, for the second screen to pick the minimap out of
 * (gx_fifo.c). Its friends list is kept current from here too
 * (hle_friends.c), and the autosave watched for (hle_autosave.c).
 *
 * The park's Yes/Nos (MnFdYesNoButton, the Pad's "Would you like to save
 * the game?" and the others) are drawn from there too, for the touch
 * controls to answer them (hle_yes_no_*). Its animations: +0xA0 and +0xC4
 * play while it opens, +0xE8 while it waits for an answer, +0x7C and
 * +0x130 while it closes (each 1 while it plays; its +0x2C stays set once
 * it has opened). Its panes are at +0x40, Yes's (a pane, 0x8046C7F0, 150
 * to the left) at +0xE40 and No's (150 to the right) at +0x300, the one
 * highlighted drawn larger: its scale (+0x44) 0.9 to the other's 0.8. */
#include <stdio.h>
#include <stdlib.h>

#include "hle.h"

void hle_friends_update(ppc_t* c);
void hle_autosave_update(ppc_t* c);

static void mark_minimap(uint32_t on) {
    g_wgpipe_write(0x08, 1);
    g_wgpipe_write(0xF0, 1);
    g_wgpipe_write(on, 4);
}

/* Whether the layout at at is named name (its name at +0xC). */
static int named(uint32_t at, const char* name) {
    for (at += 0xC; *name; name++, at++) {
        if (LD8(at) != (uint8_t)*name) return 0;
    }
    return LD8(at) == 0;
}

#define YES_NO_WAITING 0xE8 /* its animations: waiting for an answer, */
#define YES_NO_CLOSING 0x7C /* and closing (two of them) */
#define YES_NO_CLOSING2 0x130
#define YES_NO_PANES 0x40
#define YES_PANE 0xE40
#define NO_PANE 0x300
#define PANE_VTABLE 0x8046C7F0u
#define PANE_X 0x2C
#define PANE_SCALE 0x44
static uint32_t sYesNo;   /* the Yes/No layout drawn last, */
static uint64_t sYesNoAt; /* when, on the time base */
static int sYesNoWaiting; /* from its waiting till it closes */

/* The Yes/No's buttons' panes, if they're where they're expected. */
static int yes_no_panes(uint32_t* yes, uint32_t* no) {
    uint32_t panes;
    if (!sYesNo || !(panes = LD32(sYesNo + YES_NO_PANES))) return 0;
    *yes = panes + YES_PANE;
    *no = panes + NO_PANE;
    return LD32(*yes) == PANE_VTABLE && LD32(*no) == PANE_VTABLE && LD32(*yes + PANE_X) == 0xC3160000u &&
           LD32(*no + PANE_X) == 0x43160000u;
}

/* Whether a Yes/No in the park waits for an answer (drawn in the last
 * tenth of a second). */
int hle_yes_no_up(void) {
    uint32_t yes, no;
    return sYesNoAt && ppc_timebase() - sYesNoAt < PPC_TB_HZ / 10 && sYesNoWaiting && yes_no_panes(&yes, &no);
}

/* The one highlighted: Yes (1) or No (0); -1 while that's moving over. */
int hle_yes_no_highlighted(void) {
    uint32_t yes, no;
    float y, n;
    if (!hle_yes_no_up() || !yes_no_panes(&yes, &no)) return -1;
    y = (float)ld_f32(yes + PANE_SCALE);
    n = (float)ld_f32(no + PANE_SCALE);
    return y > n + 0.05f ? 1 : n > y + 0.05f ? 0 : -1;
}

/* A layout's draw. */
void f_8013CAC0(ppc_t* c) {
    int minimap = c->lr == 0x801431C8u && named(c->r[3], "MnFdMap");
    if (c->lr == 0x801431C8u && named(c->r[3], "MnFdYesNoButton")) {
        /* Waiting is taken from its waiting animation till it closes: that
         * animation starts again, a moment off, as the highlight moves. */
        if (c->r[3] != sYesNo || ppc_timebase() - sYesNoAt > PPC_TB_HZ / 10) sYesNoWaiting = 0;
        if (LD32(c->r[3] + YES_NO_WAITING)) sYesNoWaiting = 1;
        if (LD32(c->r[3] + YES_NO_CLOSING) || LD32(c->r[3] + YES_NO_CLOSING2)) sYesNoWaiting = 0;
        sYesNo = c->r[3];
        sYesNoAt = ppc_timebase();
        {
            /* RECOMP_TOUCH_LOG=1: its animations as they change. */
            static int log = -1;
            static uint32_t last;
            uint32_t now = (LD32(sYesNo + 0xA0) ? 1 : 0) | (LD32(sYesNo + YES_NO_WAITING) ? 2 : 0) |
                           (LD32(sYesNo + YES_NO_CLOSING) ? 4 : 0) | (LD32(sYesNo + YES_NO_CLOSING2) ? 8 : 0) |
                           (uint32_t)sYesNoWaiting << 4;
            if (log < 0) log = getenv("RECOMP_TOUCH_LOG") && *getenv("RECOMP_TOUCH_LOG") == '1';
            if (log && now != last)
                fprintf(stderr, "touch state: yes/no opening %u waiting %u closing %u %u, taken as waiting %u, highlighted %d\n",
                        now & 1, now >> 1 & 1, now >> 2 & 1, now >> 3 & 1, now >> 4 & 1, hle_yes_no_highlighted());
            last = now;
        }
    }
    if (minimap) hle_friends_update(c);
    if (minimap) hle_autosave_update(c); /* hle_autosave.c */
    if (minimap) mark_minimap(1);
    f_8013CAC0_orig(c);
    if (minimap) mark_minimap(0);
}
