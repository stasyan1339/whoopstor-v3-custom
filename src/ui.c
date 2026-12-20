#include "ui.h"
#include "ru_text.h"
#include "layout.h"
#include "theme.h"
#include "lcd.h"
#include "cal.h"
#include "fmt.h"
#include "chg.h"
#include "dbgscr.h"
#include "portset.h"

#define HDR_AUX_FIRST (3 + NPORTS * 3)
#define NELEM UI_MAIN_STEPS
#define NBOX  (3 + NPORTS)               /* the 3 header boxes, then the port cells */

/* What the screen shows, so that only changes are drawn.  An element is its text and colour (a dot or frame has no text: it is
 * its colour and a mark that it is drawn); a box is its colour.  Repainting a box wipes its elements, which box_draw() marks as
 * not drawn.  Marking an element not drawn (shown[e][0] = 0) is how anything is made to repaint. */
static char    XD shown[NELEM][8];
static uint16_t XD shown_fg[NELEM];
static uint16_t XD box_bg[NBOX];
static uint8_t XD next_el;

static uint8_t box_x(uint8_t i)  { return UI_BOX_X0 + i * UI_BOX_PITCH; }
static uint8_t cell_y(uint8_t p) { return UI_CELL_Y0 + (p / 3) * UI_CELL_PITCH_Y; }

static uint8_t slen(const char *s) { uint8_t n = 0; while (s[n]) n++; return n; }
static void scopy(char XD *d, const char *s) { while ((*d++ = *s++) != 0) ; }

/* Only the characters that changed are drawn: at the bus rate a whole row takes ~13 ms, a 1x2 glyph ~1 ms.  diff() finds the span
 * [d_first, d_last) of `s` (n characters) that differs from `was`, what the screen shows; 0 = nothing changed. */
static uint8_t XD d_first, d_last;
static uint8_t diff(const char XD *was, const char *s, uint8_t n)
{
    d_first = 0;
    while (d_first < n && was[d_first] == s[d_first]) d_first++;
    if (d_first == n && was[n] == 0) return 0;
    d_last = n;
    if (slen(was) == n) while (d_last > d_first && was[d_last - 1] == s[d_last - 1]) d_last--;
    return 1;
}

/* draw that span of `s`, whose first character sits at x */
static void draw_span(uint8_t x, uint8_t y, uint8_t sx, uint8_t sy, const char *s, uint16_t fg, uint16_t bg)
{
    static char XD part[ROW_COLS + 1];
    uint8_t i;
    for (i = d_first; i < d_last; i++) part[i - d_first] = s[i];
    part[d_last - d_first] = 0;
    lcd_text((uint8_t)(x + d_first * 6 * sx), y, part, sx, sy, fg, bg);
}

/* centre `text` on the 160 px wide screen at scale sx,sy */
static void centered(uint8_t y, const char *text, uint8_t sx, uint8_t sy, uint16_t fg, uint16_t bg)
{
    uint8_t w = (uint8_t)(slen(text) * 6 * sx);
    lcd_text(w >= LCD_PX_W ? 0 : (uint8_t)((LCD_PX_W - w) / 2), y, text, sx, sy, fg, bg);
}

/* White pixels from WHOOPSTOR_160x80.png, cropped to the lettering.
 * Rows are 18 bytes each, with the leftmost pixel in the high bit. */
static const CODE uint8_t SPLASH_LOGO[] = {
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xFF, 0xC0, 0x7F, 0xE3, 0xFF, 0xE1, 0xFE, 0x0F, 0xFC, 0x00,
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xFF, 0xC0, 0x7F, 0xE3, 0xFF, 0xE1, 0xFE, 0x0F, 0xFC, 0x00,
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xFF, 0xC0, 0x7F, 0xE3, 0xFF, 0xE1, 0xFE, 0x0F, 0xFC, 0x00,
    0xE0, 0x0E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x39, 0x80, 0x00, 0x1C, 0x06, 0x01, 0xCE, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x39, 0x80, 0x00, 0x1C, 0x06, 0x01, 0xCE, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x39, 0x80, 0x00, 0x1C, 0x06, 0x01, 0xCE, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x39, 0x80, 0x00, 0x1C, 0x06, 0x01, 0xCE, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x39, 0x80, 0x00, 0x1C, 0x06, 0x01, 0xCE, 0x03, 0x80,
    0xE3, 0x8E, 0x3F, 0xFE, 0x70, 0x1C, 0xE0, 0x18, 0xFF, 0xC0, 0x7F, 0x80, 0x1C, 0x06, 0x01, 0xCF, 0xFC, 0x00,
    0xE3, 0x8E, 0x3F, 0xFE, 0x70, 0x1C, 0xE0, 0x18, 0xFF, 0xC0, 0x7F, 0x80, 0x1C, 0x06, 0x01, 0xCF, 0xFC, 0x00,
    0xE3, 0x8E, 0x3F, 0xFE, 0x70, 0x1C, 0xE0, 0x18, 0xFF, 0xC0, 0x7F, 0x80, 0x1C, 0x06, 0x01, 0xCF, 0xFC, 0x00,
    0xE3, 0x8E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x00, 0x00, 0xE0, 0x1C, 0x06, 0x01, 0xCE, 0x70, 0x00,
    0xE3, 0x8E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x00, 0x00, 0xE0, 0x1C, 0x06, 0x01, 0xCE, 0x70, 0x00,
    0xFC, 0x7E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x00, 0x00, 0xE0, 0x1C, 0x06, 0x01, 0xCE, 0x0C, 0x00,
    0xFC, 0x7E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x00, 0x00, 0xE0, 0x1C, 0x06, 0x01, 0xCE, 0x0C, 0x00,
    0xFC, 0x7E, 0x38, 0x0E, 0x70, 0x1C, 0xE0, 0x18, 0xE0, 0x00, 0x00, 0xE0, 0x1C, 0x06, 0x01, 0xCE, 0x0C, 0x00,
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xE0, 0x01, 0xFF, 0x80, 0x1C, 0x01, 0xFE, 0x0E, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xE0, 0x01, 0xFF, 0x80, 0x1C, 0x01, 0xFE, 0x0E, 0x03, 0x80,
    0xE0, 0x0E, 0x38, 0x0E, 0x0F, 0xE0, 0x1F, 0xE0, 0xE0, 0x01, 0xFF, 0x80, 0x1C, 0x01, 0xFE, 0x0E, 0x03, 0x80,
};

void ui_splash_frame(uint8_t frame)
{
    static const CODE uint8_t PULSE[] = {
        31, 30, 29, 27, 24, 21, 18, 15, 12, 11,
        10, 11, 12, 15, 18, 21, 24, 27, 29, 30
    };
    uint8_t level = PULSE[frame % sizeof PULSE];
    uint8_t green = (uint8_t)((level << 1) | (level >> 4));
    uint16_t color = ((uint16_t)level << 11) | ((uint16_t)green << 5) | level;
    lcd_mono(12, 29, 137, 19, SPLASH_LOGO, color, 0x0000);
}

void ui_splash(void)
{
    lcd_fill(0, 0, LCD_PX_W, LCD_PX_H, 0x0000);
    lcd_fill(0, 11, LCD_PX_W, 4, 0xF800);
    lcd_fill(0, 65, LCD_PX_W, 4, 0xF800);
    ui_splash_frame(0);
}

static char XD mbig[8];                              /* the big line of the message on the screen, and its colour */
static uint16_t XD mbig_fg;

void ui_message(uint8_t role, const char *title, const char *line2, const char *big, const char *small)
{
    lcd_fill(0, 0, LCD_PX_W, LCD_PX_H, th(R_BG));
    centered(6, title, 1, 2, th(role), th(R_BG));
    centered(28, line2, 1, 1, th(R_TEXT), th(R_BG));
    if (big) { centered(42, big, 2, 2, th(R_WARN), th(R_BG)); scopy(mbig, big); mbig_fg = th(R_WARN); } else mbig[0] = 0;
    if (small) centered(60, small, 1, 1, th(R_DIM), th(R_BG));
}

/* The one rule for text: draw `s` (at most `max` characters) at x,y in fg on bg, only the characters that differ from `was`, the text
 * the screen shows in the colour *was_fg; a new colour redraws it all.  Then `was` holds `s`. */
static uint8_t show(char XD *was, uint16_t XD *was_fg, uint8_t max, uint8_t x, uint8_t y, uint8_t sx, uint8_t sy, uint16_t fg, uint16_t bg, const char *s)
{
    uint8_t i, n = slen(s);
    if (n > max) n = max;
    if (*was_fg != fg) { *was_fg = fg; was[0] = 0; }
    if (!diff(was, s, n)) return 0;
    draw_span(x, y, sx, sy, s, fg, bg);
    for (i = 0; i < n; i++) was[i] = s[i];
    was[n] = 0;
    return 1;
}

static uint8_t put(uint8_t e, uint8_t x, uint8_t y, uint8_t sy, uint16_t fg, uint16_t bg, const char *s)
{
    return show(shown[e], &shown_fg[e], 7, x, y, 1, sy, fg, bg, s);
}

/* The big line is drawn again in place, only the characters that changed: clearing it first would flash it. */
void ui_message_big(const char *big)
{
    uint8_t n = slen(big);
    if (n != slen(mbig)) { lcd_fill(0, 42, LCD_PX_W, 16, th(R_BG)); mbig[0] = 0; }     /* another length: all of it */
    show(mbig, &mbig_fg, 7, (uint8_t)((LCD_PX_W - n * 12) / 2), 42, 2, 2, th(R_WARN), th(R_BG), big);
}

/* the same for a coloured square (a dot, a frame): true when it has to be drawn, in colour c */
static uint8_t changed(uint8_t e, uint16_t c)
{
    if (shown[e][0] && shown_fg[e] == c) return 0;
    shown[e][0] = 1; shown_fg[e] = c;
    return 1;
}

/* box b (a header box, or port b - 3) painted in bg, its elements marked as wiped */
static void box_draw(uint8_t b, uint16_t bg)
{
    uint8_t p, x, y, k;
    char d[2];
    box_bg[b] = bg;
    if (b < 3) {
        lcd_fill(box_x(b), UI_HDR_Y, UI_BOX_W, UI_HDR_H, bg);
        shown[b][0] = 0;
        if (b) shown[HDR_AUX_FIRST + b - 1][0] = 0;
        return;
    }
    p = b - 3; x = box_x(p % 3); y = cell_y(p);
    lcd_fill(x, y, UI_BOX_W, UI_CELL_H, bg);
    d[0] = (char)('1' + p); d[1] = 0;
    lcd_text(x + UI_PORT_NUM_X, y + UI_PORT_NUM_Y, d, 1, 1, bg == th(R_FULL) ? th(R_FULLTX) : UI_C_PORT_NUM, bg);
    for (k = 0; k < 3; k++) shown[3 + p * 3 + k][0] = 0;
}

static void box(uint8_t b, uint16_t bg) { if (box_bg[b] != bg) box_draw(b, bg); }

void ui_main_init(void)
{
    uint8_t b;
    lcd_fill(0, 0, LCD_PX_W, LCD_PX_H, th(R_BG));
    for (b = 0; b < NBOX; b++) box_draw(b, th(R_BOX));
    next_el = 0;
}

/* pad with spaces to n characters, so a shorter text overwrites the previous one */
static void pad(char XD *t, uint8_t n) { uint8_t i = slen(t); while (i < n) t[i++] = ' '; t[i] = 0; }

/* a count in mAh (three digits at most, chg.h) with its sign: "+35", "-123".  Its unit is drawn after it by element() */
static void count_text(char XD *t, int16_t mah)
{
    t[0] = mah < 0 ? '-' : '+';
    fmt_u(t + 1, mah < 0 ? (uint16_t)-mah : (uint16_t)mah);
}

static void frame(uint8_t x, uint8_t y, uint16_t c)
{
    lcd_fill(x, y, UI_BOX_W, UI_FRAME, c);
    lcd_fill(x, (uint8_t)(y + UI_CELL_H - UI_FRAME), UI_BOX_W, UI_FRAME, c);
    lcd_fill(x, y, UI_FRAME, UI_CELL_H, c);
    lcd_fill((uint8_t)(x + UI_BOX_W - UI_FRAME), y, UI_FRAME, UI_CELL_H, c);
}

static uint16_t status_color(uint8_t state)
{
    switch (state) {
    case PS_CHARGE: return th(R_VOLT);
    case PS_FULL:   return th(R_FULLTX);
    case PS_FAULT:  return th(R_BAD);
    case PS_BLEED:  return th(R_INFO);
    case PS_WAIT:   return th(R_WAIT);
    default:        return th(R_WARN);
    }
}

/* some port has its own value or is off: the current box gets a marker */
static uint8_t mixed(const ui_state_t *s)
{
    uint8_t k;
    for (k = 0; k < NPORTS; k++) if (s->set[k] != PV_AUTO) return 1;
    return 0;
}

static void header(const ui_state_t *s, uint8_t e, char XD *t) REENT
{
    static const CODE char *const ALARM[] = { "", RU_INPUT_ALARM, "VCC!", RU_RAIL_ALARM, "", RU_INPUT_LIMIT_ALARM };   /* by STOP_* */
    uint16_t col = th(R_TEXT), bg = s->run ? th(R_RUN) : th(R_BOX);
    if (s->ps) {                                     /* port settings: what this is, the port, what the keys do */
        if (e == 0) scopy(t, RU_PORTS);
        else if (e == 1) {
            if (s->locked) { scopy(t, RU_PORT_LOCK); col = th(R_WARN); }
            else { scopy(t, RU_PORT_PREFIX); t[5] = (char)('1' + s->sel); t[6] = 0; }
        } else scopy(t, s->ps == 2 ? "- + OK" : "< > OK");
    } else if (e == 0) {
        fmt_a1(t, cal_set_to_ma(s->iset));
        if (mixed(s)) { uint8_t n = slen(t); t[n] = '*'; t[n + 1] = 0; }
    } else if (e == 1) {
        if (s->alarm) { scopy(t, ALARM[s->alarm]); col = th(R_WARN); }
        else if (s->usb_off && s->tphase) { scopy(t, RU_USB_OFF_SHORT); col = th(R_GOOD); }   /* 1 s in 4 */
        else { fmt_vin(t, cal_vin_mv(s->vin)); col = s->usb_off ? th(R_GOOD) : th(R_VIN); }
    } else fmt_v2(t, cal_port_mv(s->tgt));
    pad(t, 7);
    box(e, bg);
    put(e, box_x(e) + UI_HDR_TX, UI_HDR_Y + UI_HDR_TY, (!e || s->ps) ? 2 : 1, col, bg, t);
}

static void header_aux(const ui_state_t *s, uint8_t e, char XD *t) REENT
{
    uint8_t b = (uint8_t)(e - HDR_AUX_FIRST + 1);
    uint16_t bg = s->run ? th(R_RUN) : th(R_BOX);
    uint16_t fg = th(R_TEXT);
    if (s->ps) return;
    if (b == 1) {
        t[0] = '~';
        if (s->input_ma < 9995u) fmt_a2(t + 1, s->input_ma);
        else fmt_a1(t + 1, s->input_ma);
    } else {
        scopy(t, s->board_warm ? RU_BOARD_WARM : RU_BOARD_NORMAL);
        if (s->board_warm) fg = th(R_WARN);
    }
    pad(t, 7);
    box(b, bg);
    put(e, box_x(b) + UI_HDR_TX, UI_HDR_Y + UI_HDR_TY_AUX, 1, fg, bg, t);
}

/* "0.5A", the current a port charges at */
static void amps1(char XD *t, uint8_t iu) { fmt_a1(t, cal_set_to_ma(iu)); }

/* where the two text fields of a port cell sit, by part: the voltage (1x2), the line under it (1x1) */
static const CODE struct { uint8_t dx, dy, sy; } FLD[2] = { { UI_CELL_VX, UI_CELL_VY, 2 }, { UI_CELL_IX, UI_CELL_IY, 1 } };

/* One element of the screen: each branch decides the text t, its colour fg and the box colour bg, and the one put() at the end
 * draws it.  A dot or frame is not text: it is drawn by its branch, which returns. */
static void element(const ui_state_t *s, uint8_t e) REENT
{
    static char XD t[10];                      /* external RAM: direct RAM is full */
    static uint8_t XD count, ux;               /* t holds a count, which takes its unit after it */
    uint8_t k, p, part, x, y, st, off, full;
    uint16_t fg, bg;
    if (e < 3) { header(s, e, t); return; }
    if (e >= HDR_AUX_FIRST) { header_aux(s, e, t); return; }
    k = e - 3; p = k / 3; part = k % 3;
    x = box_x(p % 3); y = cell_y(p);
    st = s->state[p]; off = s->set[p] == PV_OFF;
    full = !s->ps && st == PS_FULL;                  /* a full port's cell is tinted, so it shows from across the room */
    bg = full ? th(R_FULL) : th(R_BOX);
    box(3 + p, bg);
    if (s->ps) {                                     /* port settings: the value big, what kind of value small, a frame round the selection */
        uint8_t edit = s->ps == 2 && p == s->sel;
        if (part == 0) {
            if (off) scopy(t + edit, RU_OFF); else amps1(t + edit, s->want[p]);
            if (edit) { uint8_t n; t[0] = '<'; n = slen(t); t[n] = '>'; t[n + 1] = 0; }
            pad(t, 6);
            fg = edit ? th(R_WARN) : off ? th(R_DIM) : th(R_TEXT);
        } else if (part == 1) {
            scopy(t, off ? RU_OFF : s->set[p] == PV_AUTO ? RU_AUTO : RU_PORT_OWN);
            pad(t, 5);
            fg = off || s->set[p] == PV_AUTO ? th(R_DIM) : th(R_INFO);
        } else {
            uint8_t f = p != s->sel ? 0 : !edit ? 1 : s->blink ? 2 : 3;      /* none, selected, editing (blinks) */
            uint16_t fc = f == 1 ? th(R_INFO) : f == 2 ? th(R_WARN) : th(R_BOX);
            if (changed(e, fc)) frame(x, y, fc);
            return;
        }
    } else if (part == 0) {
        fmt_v2(t, cal_port_mv(s->v[p]));
        fg = off ? th(R_DIM) : full ? th(R_FULLTX) : th(R_VOLT);
    } else if (part == 1) {
        /* A running port alternates its measured charge or estimated discharge current with the net mAh.
           Keep fault messages visible and show the requested current only before a run. */
        static const CODE char *const NAME[] = { "", RU_TEST, "", RU_REST, RU_DONE, "", RU_ERROR_SHORT, RU_WAIT };   /* by PS_* */
        fg = s->parked[p] && st == PS_CHARGE ? th(R_WARN) : status_color(st);
        count = !off && st != PS_FAULT && s->show_mah && (st == PS_CHARGE || st == PS_BLEED || s->mah[p] != 0);
        if (st == PS_IDLE && off) { scopy(t, RU_OFF); fg = th(R_DIM); }
        else if (count) count_text(t, s->mah[p]);
        else if (st == PS_IDLE && !s->run) { t[0] = '>'; amps1(t + 1, s->want[p]); fg = th(R_INFO); }
        else if (st == PS_CHARGE) fmt_a2(t, cal_port_ma(s->i[p]));
        else if (st == PS_BLEED) { t[0] = '-'; fmt_a2(t + 1, cal_port_mv(s->v[p]) / PORT_BLEED_OHM); }
        else scopy(t, NAME[st]);
        if (!count) pad(t, 6);                  /* wide enough to cover the unit of a count that was there */
    } else {
        st &= 7;
        fg = s->parked[p] && st == PS_CHARGE ? th(R_WARN) : th(R_DOT0 + st);
        if (st == PS_FAULT && !s->blink) fg = bg;              /* errors blink */
        if (changed(e, fg)) lcd_fill(x + UI_DOT_X, y + UI_DOT_Y, UI_DOT_S, UI_DOT_S, fg);
        return;
    }
    if (put(e, x + FLD[part].dx, y + FLD[part].dy, FLD[part].sy, fg, bg, t) && !s->ps && part == 1 && count) {
        ux = (uint8_t)(x + FLD[1].dx + slen(t) * 6);                       /* the unit follows the number, then background to the end of the cell */
        lcd_text(ux, y + FLD[1].dy, RU_MAH_COMPACT, 0, 1, fg, bg);
        ux = (uint8_t)(ux + 12);
        if (ux < x + UI_BOX_W) lcd_fill(ux, y + FLD[1].dy, (uint8_t)(x + UI_BOX_W - ux), 8, bg);
    }
}

static char XD dbg_shown[DBG_ROWS][DBG_COLS + 1];
static uint16_t XD dbg_col[DBG_ROWS];

void ui_text_enter(void)
{
    uint8_t r;
    lcd_fill(0, 0, LCD_PX_W, LCD_PX_H, th(R_BG));
    for (r = 0; r < DBG_ROWS; r++) dbg_shown[r][0] = 0;
}

void ui_text_row(uint8_t row, const char *text, uint16_t color)
{
    if (row >= DBG_ROWS) return;
    show(dbg_shown[row], &dbg_col[row], DBG_COLS, 0, (uint8_t)(row * 8), 1, 1, color, th(R_BG), text);
}

/* Every REFRESH_EVERY-th step the element is redrawn even if it did not change: a glitch that corrupted a few pixels would
 * otherwise stay on screen forever (only changes are drawn). */
#define REFRESH_EVERY 64         /* coprime with NELEM so all elements get a forced refresh */
static uint8_t XD refresh_div;

void ui_main_step(const ui_state_t *s)
{
    uint8_t e = next_el;
    if (++next_el == NELEM) next_el = 0;
    if (++refresh_div >= REFRESH_EVERY) {
        refresh_div = 0;
        shown[e][0] = 0;
    }
    element(s, e);
}
