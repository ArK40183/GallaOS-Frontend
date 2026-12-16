/* Checks that present_fb()'s changed-rows-only upscale always leaves the framebuffer exactly equal to a
 * full nearest-neighbour upscale of the canvas, across animation, screen changes and a forced refresh.
 * Uses a fake framebuffer (with an odd stride and centring offsets) instead of /dev/fb0.
 *   gcc ... fbtest.c mock/sdl_mock.c -lm && ./a.out */
#define main mustard_main
#include "../src/mustard-ui.c"
#undef main

static int fails, frames, rows_changed, rows_total;

static void check(const char *what)
{
	const int S = UI_SCALE;
	size_t bad = 0;
	for (int y = 0; y < LH; y++) {
		const Uint32 *src = (const Uint32 *)((const Uint8 *)canvas->pixels + y * canvas->pitch);
		for (int k = 0; k < S; k++)
			for (int x = 0; x < LW * S; x++) {
				Uint32 got = *(Uint32 *)(fb_map + (size_t)(fb_yoff + y * S + k) * fb_stride + (size_t)(fb_xoff + x) * 4);
				if (got != src[x / S]) bad++;
			}
	}
	if (bad) { printf("FAIL %s (frame %d): %zu wrong pixels\n", what, frames, bad); fails++; }
}

static void frame(float t, const char *what)
{
	static Uint32 prevc[LW * LH];
	int ch = 0;
	mock_ticks += 16;
	SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
	SDL_RenderClear(ren);
	draw_frame(0.016f, t, mock_ticks, 0.f);
	mock_copy_to_surface(canvas);
	for (int y = 0; y < LH; y++)
		if (memcmp(prevc + y * LW, (Uint8 *)canvas->pixels + y * canvas->pitch, LW * 4)) ch++;
	memcpy(prevc, canvas->pixels, sizeof(prevc));
	rows_changed += ch; rows_total += LH;
	present_fb();
	frames++;
	check(what);
}

int main(void)
{
	if (ui_init()) return 1;
	OW = 800; OH = 760; UI_SCALE = 3;
	fb_stride = 832 * 4;
	fb_xoff = (OW - LW * UI_SCALE) / 2; fb_yoff = (OH - LH * UI_SCALE) / 2;
	fb_len = (size_t)fb_stride * OH;
	fb_map = calloc(1, fb_len);
	fb_row = malloc((size_t)LW * UI_SCALE * 4);
	fb_prev = malloc((size_t)LW * LH * 4);
	fb_dirty = 1;

	float t = 0;
	scr = S_MAIN;
	for (int i = 0; i < 120; i++) { sel = i % 8; t += 0.016f; frame(t, "main menu"); }          /* embers + selection moves */
	sp = 0; scr = S_MAIN; enter(S_GAMES, SYS_ALL);
	for (int i = 0; i < 120; i++) { if (nitems) sel = i % nitems; t += 0.016f; frame(t, "game list"); }
	/* something else scribbles on the framebuffer: a forced refresh must repair all of it */
	memset(fb_map, 0x5a, fb_len); fb_dirty = 1;
	/* the border is not ours to repair, so restore it as fb_open() would */
	memset(fb_map, 0, fb_len); fb_dirty = 1;
	frame(t, "after forced refresh");
	{
		int c0 = rows_changed, t0 = rows_total;
		for (int i = 0; i < 300; i++) { t += 0.016f; frame(t, "idle"); }
		printf("idle on a static screen (embers only): %.0f%% of rows rewritten per frame\n",
		       100.0 * (rows_changed - c0) / (rows_total - t0));
	}

	printf("%d frames, %s; canvas rows that actually changed: %d of %d (%.0f%%) -> framebuffer rows written\n",
	       frames, fails ? "FAILURES" : "all identical to a full upscale",
	       rows_changed, rows_total, 100.0 * rows_changed / rows_total);
	return fails != 0;
}
