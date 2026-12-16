/* Renders the boot-up animation to an MP4 at 60 fps through the same draw code the device runs.
 *   boot_video <out.mp4> [pixels, default 960] [logo.ppm, P6 at that size: shown first, as the boot logo is on the device]
 * Needs ffmpeg. The logo comes from galla-display (build it with -DGALLA_LOGO_PREVIEW). */
#define main mustard_main
#define CANVAS_SYNC() mock_copy_to_surface(canvas)
#include "../src/mustard-ui.c"
#undef main

#define FPS 60

static void emit(FILE *ff, const char *path)
{
	static unsigned char buf[1 << 20];
	FILE *f = fopen(path, "rb");
	size_t n;
	if (!f) return;
	while ((n = fread(buf, 1, sizeof(buf), f)) > 0) fwrite(buf, 1, n, ff);
	fclose(f);
}

int main(int argc, char **argv)
{
	char cmd[PATH_MAX + 256];
	if (argc < 2) { fprintf(stderr, "usage: boot_video <out.mp4> [pixels] [logo.ppm]\n"); return 1; }
	int px = argc > 2 ? atoi(argv[2]) : 960;
	const char *logo = argc > 3 ? argv[3] : NULL;
	mock_out_w = mock_out_h = px;
	if (system("rm -rf " ROMS_ROOT "; mkdir -p " ROMS_ROOT "/roms/gb " ROMS_ROOT "/galla")) return 1;
	if (ui_init()) return 1;
	batt_pct = 76; batt_chg = 0; batt_next = 0xffffffffu;
	snprintf(cmd, sizeof(cmd), "ffmpeg -loglevel error -y -f image2pipe -framerate %d -vcodec ppm -i - "
	         "-c:v libx264 -preset slow -crf 14 -pix_fmt yuv420p -movflags +faststart '%s'", FPS, argv[1]);
	FILE *ff = popen(cmd, "w");
	if (!ff) return 1;

	for (int i = 0; logo && i < FPS * 12 / 10; i++) emit(ff, logo);           /* 1.2 s of boot logo */

	scr = S_MAIN; sp = 0; sel = 0; confirm = 0;
	boot_begin();
	int done_at = -1;
	for (int frame = 0;; frame++) {
		Uint32 ms = (Uint32)((double)frame * 1000.0 / FPS + .5);
		mock_ticks = ms;
		if (bu_on) {
			if (boot_draw(1.f / FPS, ms / 1000.f, ms)) { boot_end(); done_at = (int)ms; }
		} else {
			SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
			SDL_RenderClear(ren);
			if (done_at >= 0 && (int)ms - done_at > 450 && sel == 0) sel = 1;   /* the menu is live afterwards */
			draw_frame(1.f / FPS, ms / 1000.f, ms, 0.f);
		}
		mock_dump("/tmp/galla-bv.ppm");
		emit(ff, "/tmp/galla-bv.ppm");
		if (done_at >= 0 && (int)ms - done_at > 1000) break;
	}
	pclose(ff);
	return 0;
}
