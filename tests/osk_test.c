/* Logic tests for the on-screen keyboard (src/mustard-osk.h): editing, caret, shift, limits, callbacks.
 * Like snapshot.c it #includes the launcher so it can drive the real keyboard through its real input path. */
#define main mustard_main
#include "../src/mustard-ui.c"
#undef main

static int fails, checks;
static char got[OSK_MAX];
static int done_n, cancel_n;

#define CHECK(c) do { checks++; if (!(c)) { fails++; printf("FAIL line %d: %s\n", __LINE__, #c); } } while (0)

static void on_done(const char *t, void *ud) { snprintf(got, sizeof(got), "%s", t); done_n++; }
static void on_cancel(void *ud) { cancel_n++; }

static void open_cfg(int maxlen, int minlen, int flags, const char *text)
{
	got[0] = 0; done_n = cancel_n = 0;
	osk_open(&(OskCfg){ .title = "t", .text = text, .maxlen = maxlen, .minlen = minlen, .flags = flags, .done = on_done, .cancel = on_cancel });
}

/* press the key at (r, c) the way the pad does: move the highlight, then A */
static void tap(int r, int c) { osk.r = r; osk.c = c; osk_input(A_OK, -1); }
static void btn(int code) { osk_input(A_NONE, code); }

int main(void)
{
	/* typing, caret, insert in the middle, delete */
	open_cfg(20, 0, 0, NULL);
	osk_insert_text("hello");
	CHECK(!strcmp(osk.buf, "hello") && osk.pos == 5);
	btn(kmap[M_L]); btn(kmap[M_L]);
	osk_insert_text("X");
	CHECK(!strcmp(osk.buf, "helXlo") && osk.pos == 4);
	osk_input(A_X, -1);
	CHECK(!strcmp(osk.buf, "hello") && osk.pos == 3);
	btn(kmap[M_R]); btn(kmap[M_R]); btn(kmap[M_R]);                  /* stops at the end */
	CHECK(osk.pos == 5);
	osk_close();

	/* the on-screen keys: q is row 1 col 0, space and delete are on the bottom row */
	open_cfg(20, 0, 0, NULL);
	tap(1, 0); tap(4, OSK_SPACE); tap(1, 1);
	CHECK(!strcmp(osk.buf, "q w"));
	tap(4, OSK_DEL);
	CHECK(!strcmp(osk.buf, "q "));
	osk_close();

	/* shift: once is used up by one letter, lock stays, symbols page 2 is a different set */
	open_cfg(20, 0, 0, NULL);
	tap(4, OSK_SHIFT); CHECK(osk.shift == OSK_ONCE);
	tap(1, 0); tap(1, 0);
	CHECK(!strcmp(osk.buf, "Qq") && osk.shift == OSK_OFF);
	btn(BTN_SEL_CODE); btn(BTN_SEL_CODE); CHECK(osk.shift == OSK_LOCK);
	tap(1, 0); tap(1, 0);
	CHECK(!strcmp(osk.buf, "QqQQ") && osk.shift == OSK_LOCK);
	btn(kmap[M_Y]); CHECK(osk.sym && osk.shift == OSK_OFF);
	CHECK(osk_key(1, 0) == '!' && osk_key(2, 0) == '-');
	btn(BTN_SEL_CODE); CHECK(osk_key(1, 0) == '`' && osk_key(1, 1) == '~');
	btn(kmap[M_Y]); CHECK(!osk.sym);
	osk_close();

	/* autocap: the first letter and the letter after a space are capitals, the rest are not */
	open_cfg(40, 0, OSK_AUTOCAP, "");
	CHECK(osk.shift == OSK_ONCE);
	tap(1, 0); CHECK(osk.shift == OSK_OFF);
	tap(1, 1); tap(4, OSK_SPACE); CHECK(osk.shift == OSK_ONCE);
	tap(1, 2);
	CHECK(!strcmp(osk.buf, "Qw E"));
	osk_close();

	/* length limit is in bytes and never splits a character */
	open_cfg(5, 0, 0, NULL);
	osk_insert_text("abcdefgh");
	CHECK(!strcmp(osk.buf, "abcde"));
	osk_close();
	open_cfg(8, 0, 0, "Pok\xC3\xA9mon");                            /* 8 bytes, 7 characters */
	CHECK(osk.pos == 8);
	btn(kmap[M_L]); btn(kmap[M_L]); btn(kmap[M_L]); btn(kmap[M_L]);   /* n, o, m, then over both bytes of e-acute */
	CHECK(osk.pos == 3);
	btn(kmap[M_R]);
	CHECK(osk.pos == 5);                                             /* stepped over both bytes of e-acute */
	osk_input(A_X, -1);
	CHECK(!strcmp(osk.buf, "Pokmon") && osk.pos == 3);
	osk_close();
	open_cfg(4, 0, 0, "Pok\xC3\xA9mon");                             /* cut to 4 bytes: "Pok" (never half an e-acute) */
	CHECK(!strcmp(osk.buf, "Pok"));
	osk_close();

	/* Done: trims a name, keeps a password's trailing space, blocks until minlen, wipes afterwards */
	open_cfg(30, 0, 0, "name  ");
	btn(BTN_STA_CODE);
	CHECK(done_n == 1 && !strcmp(got, "name") && !osk_active());
	CHECK(osk.buf[0] == 0 && osk.title[0] == 0);
	open_cfg(30, 8, OSK_PASSWORD, "abc");
	btn(BTN_STA_CODE);
	CHECK(done_n == 0 && osk_active());
	osk_insert_text("defgh ");
	btn(BTN_STA_CODE);
	CHECK(done_n == 1 && !strcmp(got, "abcdefgh ") && !osk_active());
	open_cfg(30, 0, 0, "");                                          /* empty is allowed when minlen is 0 */
	tap(4, OSK_DONE);
	CHECK(done_n == 1 && got[0] == 0);

	/* Cancel: callback runs, Done does not, text is gone */
	open_cfg(30, 0, 0, "secret");
	osk_input(A_BACK, -1);
	CHECK(cancel_n == 1 && done_n == 0 && !osk_active() && !osk.buf[0]);

	/* R2 only reveals a password field */
	open_cfg(30, 0, 0, "x");
	btn(kmap[M_R2]); CHECK(!osk.reveal);
	osk_close();
	open_cfg(30, 0, OSK_PASSWORD, "x");
	btn(kmap[M_R2]); CHECK(osk.reveal);
	btn(kmap[M_R2]); CHECK(!osk.reveal);
	osk_close();

	/* navigation: wraps both ways, and up/down land on the nearest key (space sits under the middle of the keyboard) */
	open_cfg(30, 0, 0, NULL);
	osk.r = 0; osk.c = 0;
	osk_input(A_LEFT, -1); CHECK(osk.c == 9);
	osk_input(A_RIGHT, -1); CHECK(osk.c == 0);
	osk_input(A_UP, -1); CHECK(osk.r == 4);
	osk.r = 3; osk.c = 4;                                            /* "v": centre x = 4*22+10 = 98 */
	osk_input(A_DOWN, -1); CHECK(osk.r == 4 && osk.c == OSK_SPACE);
	osk_input(A_UP, -1); CHECK(osk.r == 3 && (osk.c == 4 || osk.c == 5));
	osk.r = 4; osk.c = OSK_DONE; osk_input(A_DOWN, -1); CHECK(osk.r == 0 && osk.c == 9);
	osk_close();

	/* the field scrolls to keep the caret visible */
	open_cfg(100, 0, 0, NULL);
	osk_insert_text("0123456789012345678901234567890123456789");   /* 40 chars, the field holds OSK_CELLS */
	CHECK(osk.scroll == 40 - (OSK_CELLS - 1));
	for (int i = 0; i < 40; i++) btn(kmap[M_L]);
	CHECK(osk.pos == 0 && osk.scroll == 0);
	osk_close();

	/* every key of every page is a printable ASCII character */
	open_cfg(30, 0, 0, NULL);
	for (int sym = 0; sym < 2; sym++)
		for (int sh = 0; sh < 2; sh++) {
			osk.sym = sym; osk.shift = sh;
			for (int r = 0; r < 4; r++) for (int c = 0; c < 10; c++) CHECK(osk_key(r, c) >= 33 && osk_key(r, c) < 127);
		}
	osk_close();

	printf("osk: %d checks, %d failed\n", checks, fails);
	return fails != 0;
}
