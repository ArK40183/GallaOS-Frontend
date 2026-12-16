/*
 * mustard-osk.h - OSK, the Mustard on-screen keyboard.
 *
 * One keyboard for every text box in the launcher. A screen that needs text fills an OskCfg and calls osk_open();
 * the main loop sends it every action while osk_active() and calls osk_draw() last in the frame. Nothing else
 * about the keyboard leaks out: there is no shared buffer, no per-screen "keyboard is open" flag.
 *
 *     osk_open(&(OskCfg){ .title = "Rename", .text = current, .maxlen = 100,
 *                         .flags = OSK_AUTOCAP, .done = on_name, .ud = NULL });
 *
 * Look: a sheet docked to the bottom of the 240x240 canvas that slides up over a dimmed screen. Soft-cornered keys on
 * the launcher's own palette (K_PANEL keys, K_RED cursor, K_REDM accent), so every theme colour applies by itself.
 * A text field with a real caret, a length counter, and shift / caps lock / two symbol pages.
 *
 * Controls (the names are the mapped buttons, see kmap[]):
 *     D-pad  move over the keys          A      press the key
 *     B      cancel                      X      delete before the caret
 *     Y      letters <-> symbols         Select shift (once -> caps lock -> off)
 *     Start  done                        L1/R1  caret left / right
 *     R2     show / hide the text (password fields only)
 *
 * This header is included by mustard-ui.c after the drawing helpers (rect, pbox, text, K_* ...) and the button map, and
 * relies on them; it is not a standalone translation unit.
 */
#ifndef MUSTARD_OSK_H
#define MUSTARD_OSK_H

#define OSK_UNUSED __attribute__((unused))

enum {
	OSK_PASSWORD = 1,                                  /* mask what is typed (R2 reveals it); no trimming on Done */
	OSK_AUTOCAP  = 2,                                  /* first letter of the text and of each word starts capital */
};

typedef struct {
	const char *title;                                 /* "Rename", "Wi-Fi password" */
	const char *hint;                                  /* dim text beside the title (network name, ...), may be NULL */
	const char *text;                                  /* initial contents, may be NULL */
	int maxlen;                                        /* in bytes, 1..127; 0 = 100 */
	int minlen;                                        /* Done does nothing until the text is at least this long */
	int flags;
	void (*done)(const char *text, void *ud);          /* Done pressed; the keyboard is already closed and wiped */
	void (*cancel)(void *ud);                          /* B pressed (may be NULL) */
	void *ud;
} OskCfg;

/* ------------------------------------------------------------------ layout */

#define OSK_MAX   128
#define OSK_CW    20                                   /* key width of the 4 character rows */
#define OSK_KH    15                                   /* key height */
#define OSK_GAP   2
#define OSK_ROWW  (10 * OSK_CW + 9 * OSK_GAP)          /* 218 */
#define OSK_DH    140                                  /* sheet height */
#define OSK_CELLS ((OSK_ROWW - 10 + 1) / PXF_ADV)      /* characters the field shows at once */
#define OSK_SLIDE 170                                  /* ms, sheet slide-up */

enum { OSK_SHIFT, OSK_SYM, OSK_SPACE, OSK_DEL, OSK_DONE };   /* columns of the bottom row */
enum { OSK_OFF, OSK_ONCE, OSK_LOCK };                       /* shift states */

static const char *const OSK_L[4]  = { "1234567890", "qwertyuiop", "asdfghjkl-", "zxcvbnm._'" };
static const char *const OSK_S1[4] = { "1234567890", "!@#$%^&*()", "-_=+[]{};:", "'\"<>,./?\\|" };
static const char *const OSK_S2[4] = { "1234567890", "`~|\\<>[]{}", "()%&*+=-_/", ".,:;!?'\"#@" };

static struct {
	int open;
	char buf[OSK_MAX];
	int pos;                                           /* caret, a byte offset on a character boundary */
	int scroll;                                        /* first visible character of the field */
	int maxlen, minlen, flags;
	char title[40], hint[48];
	void (*done)(const char *, void *);
	void (*cancel)(void *);
	void *ud;
	int r, c;                                          /* highlighted key: row 0-3 characters, row 4 actions */
	int shift, sym, reveal;
	int fr, fc;                                        /* key that was just pressed (flashes) */
	Uint32 t0, last_act, typed_at, flash_t, warn_t;
} osk;

/* -------------------------------------------------------------- utf-8 steps */

static int osk_cps(const char *s, int bytes)           /* characters in the first `bytes` bytes */
{
	int n = 0;
	for (int i = 0; i < bytes && s[i]; i++) if ((s[i] & 0xC0) != 0x80) n++;
	return n;
}

static int osk_off(const char *s, int cp)              /* byte offset of character number `cp` */
{
	int i = 0;
	while (s[i] && cp > 0) { i++; while ((s[i] & 0xC0) == 0x80) i++; cp--; }
	return i;
}

static int osk_prev(int p)                             /* boundary before p */
{
	if (p <= 0) return 0;
	p--;
	while (p > 0 && (osk.buf[p] & 0xC0) == 0x80) p--;
	return p;
}

static int osk_next(int p)
{
	if (!osk.buf[p]) return p;
	p++;
	while ((osk.buf[p] & 0xC0) == 0x80) p++;
	return p;
}

/* ------------------------------------------------------------------- state */

static int osk_active(void) { return osk.open; }

static void osk_fit(void)                              /* keep the caret inside the visible part of the field */
{
	int cp = osk_cps(osk.buf, osk.pos);
	if (cp < osk.scroll) osk.scroll = cp;
	if (cp - osk.scroll > OSK_CELLS - 1) osk.scroll = cp - (OSK_CELLS - 1);
	if (osk.scroll < 0) osk.scroll = 0;
}

static void osk_autocap(void)                          /* AUTOCAP: a capital at the start of the text and of each word */
{
	if ((osk.flags & OSK_AUTOCAP) && osk.shift != OSK_LOCK)
		osk.shift = (osk.pos == 0 || osk.buf[osk.pos - 1] == ' ') ? OSK_ONCE : OSK_OFF;
}

static void osk_open(const OskCfg *cfg)
{
	memset(&osk, 0, sizeof(osk));
	osk.maxlen = cfg->maxlen > 0 && cfg->maxlen < OSK_MAX ? cfg->maxlen : 100;
	osk.minlen = cfg->minlen;
	osk.flags = cfg->flags;
	osk.done = cfg->done; osk.cancel = cfg->cancel; osk.ud = cfg->ud;
	snprintf(osk.title, sizeof(osk.title), "%s", cfg->title ? cfg->title : "");
	snprintf(osk.hint, sizeof(osk.hint), "%s", cfg->hint ? cfg->hint : "");
	if (cfg->text) {
		snprintf(osk.buf, sizeof(osk.buf), "%s", cfg->text);
		if ((int)strlen(osk.buf) > osk.maxlen) {          /* cut on a character boundary */
			int cut = osk.maxlen;
			while (cut > 0 && (osk.buf[cut] & 0xC0) == 0x80) cut--;
			osk.buf[cut] = 0;
		}
	}
	osk.pos = (int)strlen(osk.buf);
	osk.r = 1; osk.c = 0;
	osk.fr = -1;
	osk.t0 = osk.last_act = SDL_GetTicks();
	osk.open = 1;
	osk_autocap();
	osk_fit();
}

static void osk_close(void)                            /* wipes the text: it may be a password */
{
	memset(&osk, 0, sizeof(osk));
}

static int osk_put(const char *s)                      /* insert at the caret; 0 if it would not fit */
{
	int n = (int)strlen(s), len = (int)strlen(osk.buf);
	if (!osk.open || !n || len + n > osk.maxlen) return 0;
	memmove(osk.buf + osk.pos + n, osk.buf + osk.pos, (size_t)(len - osk.pos + 1));
	memcpy(osk.buf + osk.pos, s, (size_t)n);
	osk.pos += n;
	osk.typed_at = SDL_GetTicks();
	osk_autocap();
	osk_fit();
	return 1;
}

/* programmatic typing (tests; also the hook for a paste or a physical keyboard later) */
OSK_UNUSED static void osk_insert_text(const char *s)
{
	while (*s) {
		const char *e = s + 1;
		while ((*e & 0xC0) == 0x80) e++;
		char one[8];
		snprintf(one, sizeof(one), "%.*s", (int)(e - s), s);
		if (!osk_put(one)) break;
		s = e;
	}
}

static void osk_del(void)
{
	if (osk.pos <= 0) return;
	int p = osk_prev(osk.pos), len = (int)strlen(osk.buf);
	memmove(osk.buf + p, osk.buf + osk.pos, (size_t)(len - osk.pos + 1));
	osk.pos = p;
	osk_autocap();
	osk_fit();
}

static void osk_caret(int dir)
{
	osk.pos = dir < 0 ? osk_prev(osk.pos) : osk_next(osk.pos);
	osk_fit();
}

static void osk_shift_press(void)
{
	if (osk.sym) osk.shift = osk.shift ? OSK_OFF : OSK_LOCK;   /* symbols: page 1 <-> page 2 */
	else osk.shift = osk.shift == OSK_OFF ? OSK_ONCE : osk.shift == OSK_ONCE ? OSK_LOCK : OSK_OFF;
}

static void osk_sym_press(void)
{
	osk.sym ^= 1;
	osk.shift = OSK_OFF;
	osk_autocap();
}

/* length of what Done would hand over: a name loses its trailing spaces, a password keeps them */
static int osk_out_len(void)
{
	int l = (int)strlen(osk.buf);
	if (!(osk.flags & OSK_PASSWORD)) while (l && osk.buf[l - 1] == ' ') l--;
	return l;
}

static void osk_commit(void)
{
	char out[OSK_MAX];
	size_t l;
	snprintf(out, sizeof(out), "%s", osk.buf);
	if (!(osk.flags & OSK_PASSWORD)) {                 /* a password may end in a space; a name may not */
		l = strlen(out);
		while (l && out[l - 1] == ' ') out[--l] = 0;
	}
	/* the minimum applies to what is handed over, so a name made only of spaces cannot pass as "long enough" */
	if ((int)strlen(out) < osk.minlen) { memset(out, 0, sizeof(out)); osk.warn_t = SDL_GetTicks(); return; }
	void (*done)(const char *, void *) = osk.done;
	void *ud = osk.ud;
	osk_close();
	if (done) done(out, ud);
	memset(out, 0, sizeof(out));
}

static void osk_cancel(void)
{
	void (*cancel)(void *) = osk.cancel;
	void *ud = osk.ud;
	osk_close();
	if (cancel) cancel(ud);
}

/* ---------------------------------------------------------------- the keys */

static int osk_cols(int r) { return r < 4 ? 10 : 5; }

/* x offset and width of key (r, c) inside the 218-px grid */
static void osk_geom(int r, int c, int *x, int *w)
{
	static const int AW[5] = { 3, 3, 8, 3, 4 };         /* bottom row, in 10-px units */
	if (r < 4) { *x = c * (OSK_CW + OSK_GAP); *w = OSK_CW; return; }
	int u = (OSK_ROWW - 4 * OSK_GAP) / 21, px = 0;
	for (int i = 0; i < c; i++) px += AW[i] * u + OSK_GAP;
	*x = px; *w = AW[c] * u;
}

static int osk_nearest(int r, int cx)                  /* the key of row r whose centre is closest to cx */
{
	int best = 0, bd = 1 << 30;
	for (int c = 0; c < osk_cols(r); c++) {
		int x, w;
		osk_geom(r, c, &x, &w);
		int d = abs(x + w / 2 - cx);
		if (d < bd) { bd = d; best = c; }
	}
	return best;
}

static char osk_key(int r, int c)
{
	char ch = osk.sym ? (osk.shift ? OSK_S2 : OSK_S1)[r][c] : OSK_L[r][c];
	return (!osk.sym && osk.shift && ch >= 'a' && ch <= 'z') ? (char)(ch - 32) : ch;
}

static void osk_press_key(void)
{
	osk.fr = osk.r; osk.fc = osk.c; osk.flash_t = SDL_GetTicks();
	if (osk.r < 4) {
		char s[2] = { osk_key(osk.r, osk.c), 0 };
		if (osk_put(s) && !osk.sym && osk.shift == OSK_ONCE) { osk.shift = OSK_OFF; osk_autocap(); }
		return;
	}
	switch (osk.c) {
	case OSK_SHIFT: osk_shift_press(); break;
	case OSK_SYM:   osk_sym_press(); break;
	case OSK_SPACE: osk_put(" "); break;
	case OSK_DEL:   osk_del(); break;
	case OSK_DONE:  osk_commit(); break;
	}
}

/* one action per call, as the main loop hands them out; rp is this frame's raw button press (-1 = none) */
static void osk_input(int act, int rp)
{
	if (!osk.open) return;
	osk.last_act = SDL_GetTicks();
	if (rp >= 0) {
		if (rp == BTN_STA_CODE)  { osk_commit(); return; }
		if (rp == BTN_SEL_CODE)  { osk_shift_press(); return; }
		if (rp == kmap[M_Y])     { osk_sym_press(); return; }
		if (rp == kmap[M_L])     { osk_caret(-1); return; }
		if (rp == kmap[M_R])     { osk_caret(1); return; }
		if (rp == kmap[M_R2] && (osk.flags & OSK_PASSWORD)) { osk.reveal ^= 1; return; }
	}
	if (act == A_X) { osk_del(); return; }
	if (act == A_BACK) { osk_cancel(); return; }
	if (act == A_UP || act == A_DOWN) {
		int x, w;
		osk_geom(osk.r, osk.c, &x, &w);
		osk.r = act == A_UP ? (osk.r + 4) % 5 : (osk.r + 1) % 5;
		osk.c = osk_nearest(osk.r, x + w / 2);
	} else if (act == A_LEFT) osk.c = (osk.c + osk_cols(osk.r) - 1) % osk_cols(osk.r);
	else if (act == A_RIGHT) osk.c = (osk.c + 1) % osk_cols(osk.r);
	else if (act == A_OK) osk_press_key();
}

/* ----------------------------------------------------------------- drawing */

static void osk_icon(const char *const *rows, int n, int x, int y, Col c)
{
	for (int j = 0; j < n; j++)
		for (int i = 0; rows[j][i]; i++)
			if (rows[j][i] == '#') rect(x + i, y + j, 1, 1, c);
}

static const char *const OSK_IC_SHIFT[7] = { "...#...", "..#.#..", ".#...#.", "##...##", ".#...#.", ".#...#.", ".#####." };
static const char *const OSK_IC_SHIFTF[7] = { "...#...", "..###..", ".#####.", "#######", "..###..", "..###..", "..###.." };
static const char *const OSK_IC_BACK[5] = { "..#......", ".##......", "#########", ".##......", "..#......" };

static void osk_draw_key(int gx, int gy, int r, int c, Uint32 now)
{
	int x, w, kx, ky = gy + r * (OSK_KH + OSK_GAP);
	osk_geom(r, c, &x, &w);
	kx = gx + x;
	int on = r == osk.r && c == osk.c;
	int flash = osk.fr == r && osk.fc == c && now - osk.flash_t < 110;
	int act = r == 4;
	int ready = osk_out_len() >= osk.minlen;   /* same test as osk_commit(), so DONE never looks live when it would refuse */
	Col fill = act ? K_REDD : K_PANEL, ink = K_DIM;

	if (act && c == OSK_DONE) { fill = ready ? K_REDM : K_PANEL; if (!ready) ink = K_MUTE; }
	if (act && c == OSK_SHIFT && osk.shift) fill = K_REDM;
	if (act && c == OSK_SYM && osk.sym) fill = K_REDM;
	if (on) { pbox(kx - 1, ky - 1, w + 2, OSK_KH + 2, K_RED, K_REDL); ink = K_WHITE; }
	else pbox(kx, ky, w, OSK_KH, fill, fill);
	if (flash) { pbox(kx - 1, ky - 1, w + 2, OSK_KH + 2, K_REDL, K_WHITE); ink = K_REDD; }
	if (on || flash) rect(kx + 1, ky, w - 2, 1, flash ? K_WHITE : K_REDL);

	int cx = kx + w / 2, ty = ky + 4;
	if (!act) {
		char lab[2] = { osk_key(r, c), 0 };
		text(lab, 1, ink, cx, ty, T_C | T_FLAT, 255);
		return;
	}
	switch (c) {
	case OSK_SHIFT:
		if (osk.sym) text(osk.shift ? "2/2" : "1/2", 1, on || osk.shift ? K_WHITE : ink, cx, ty, T_C | T_FLAT, 255);
		else {
			osk_icon(osk.shift ? OSK_IC_SHIFTF : OSK_IC_SHIFT, 7, cx - 3, ky + 4, on || osk.shift ? K_WHITE : ink);
			if (osk.shift == OSK_LOCK) rect(cx - 4, ky + OSK_KH - 3, 9, 1, K_REDL);
		}
		break;
	case OSK_SYM:
		text(osk.sym ? "ABC" : "123", 1, on || osk.sym ? K_WHITE : ink, cx, ty, T_C | T_FLAT, 255);
		break;
	case OSK_SPACE:
		rect(cx - 14, ky + 8, 29, 1, on ? K_WHITE : K_MUTE);
		rect(cx - 14, ky + 6, 1, 3, on ? K_WHITE : K_MUTE);
		rect(cx + 14, ky + 6, 1, 3, on ? K_WHITE : K_MUTE);
		break;
	case OSK_DEL:
		osk_icon(OSK_IC_BACK, 5, cx - 4, ky + 5, on ? K_WHITE : ink);
		break;
	case OSK_DONE:
		text("DONE", 1, on && ready ? K_WHITE : ink, cx, ty, T_C | T_FLAT, 255);
		break;
	}
}

static void osk_draw(void)
{
	if (!osk.open) return;
	Uint32 now = SDL_GetTicks();
	float t = clampf((float)(now - osk.t0) / OSK_SLIDE, 0.f, 1.f), e = 1.f - (1.f - t) * (1.f - t) * (1.f - t);
	int y0 = LH - OSK_DH + (int)((1.f - e) * OSK_DH);
	int gx = (LW - OSK_ROWW) / 2, gy = y0 + 36;

	rect_a(0, 0, LW, LH, K_BLACK, (int)(190 * e));
	rect_a(0, y0 - 3, LW, 3, K_BLACK, 70);             /* soft lift above the sheet */
	rect(0, y0, LW, LH - y0, K_SHADE);
	rect(0, y0, LW, 1, K_RED);
	rect(0, y0 + 1, LW, 1, K_REDD);

	/* title, hint and counter */
	int len = (int)strlen(osk.buf), short_ = osk_out_len() < osk.minlen;
	char tmp[64], cnt[32];
	text(osk.title, 1, K_WHITE, gx + 1, y0 + 7, T_L | T_BOLD, 255);
	if (osk.hint[0]) {
		int tw = text_w(osk.title, 1, T_BOLD);
		fit_text(osk.hint, 1, OSK_ROWW - tw - 84, tmp, sizeof(tmp));
		text(tmp, 1, K_MUTE, gx + 1 + tw + 8, y0 + 7, T_L | T_FLAT, 255);
	}
	if (short_) snprintf(cnt, sizeof(cnt), "%d/%d  min %d", len, osk.maxlen, osk.minlen);
	else snprintf(cnt, sizeof(cnt), "%d/%d", len, osk.maxlen);
	text(cnt, 1, short_ ? (now - osk.warn_t < 600 ? K_WHITE : K_REDL) : K_MUTE, gx + OSK_ROWW - 1, y0 + 7, T_R | T_FLAT, 255);

	/* the text field */
	int fy = y0 + 17, ix = gx + 5;
	pbox(gx, fy, OSK_ROWW, 15, K_BLACK, now - osk.warn_t < 600 ? K_REDL : K_REDM);
	rect(gx + 2, fy + 13, OSK_ROWW - 4, 1, K_RED);
	if (!len) text("Type here", 1, K_MUTE, ix, fy + 4, T_L | T_FLAT, 255);
	else {
		char disp[OSK_MAX * 2], vis[OSK_CELLS * 4 + 4];
		int d = 0, n = osk_cps(osk.buf, len);
		int hide = (osk.flags & OSK_PASSWORD) && !osk.reveal;
		int show_last = hide && osk.pos == len && now - osk.typed_at < 700;
		for (int i = 0, b = 0; i < n && d < (int)sizeof(disp) - 5; i++) {
			int nb = osk_next(b);
			if (!hide || (show_last && i == n - 1)) { memcpy(disp + d, osk.buf + b, (size_t)(nb - b)); d += nb - b; }
			else disp[d++] = '*';
			b = nb;
		}
		disp[d] = 0;
		int from = osk_off(disp, osk.scroll), to = osk_off(disp, osk.scroll + OSK_CELLS);
		snprintf(vis, sizeof(vis), "%.*s", to - from, disp + from);
		text(vis, 1, K_WHITE, ix, fy + 4, T_L | T_FLAT, 255);
	}
	int blink = ((now - osk.last_act) / 450) % 2 == 0;
	if (blink) rect(ix + (osk_cps(osk.buf, osk.pos) - osk.scroll) * PXF_ADV - 1, fy + 3, 1, 9, K_REDL);

	/* keys */
	for (int r = 0; r < 5; r++)
		for (int c = 0; c < osk_cols(r); c++)
			if (!(r == osk.r && c == osk.c)) osk_draw_key(gx, gy, r, c, now);
	osk_draw_key(gx, gy, osk.r, osk.c, now);           /* the highlighted key last: it is drawn 1 px larger */

	/* hints */
	Hint h[] = { { "B", "Back" }, { "X", "Del" }, { "Y", "Sym" }, { "S", "Shift" }, { "+", "Done" } };
	draw_hints(h, 5, (LW - hints_w(h, 5)) / 2, y0 + OSK_DH - 16);
}

#endif /* MUSTARD_OSK_H */
