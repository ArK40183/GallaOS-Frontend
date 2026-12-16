/* Renders the Shutdown flow (main menu -> Shutdown -> confirm -> power-off animation) to an MP4 at 60 fps,
 * through the same draw code the device runs.   usage: power_video <out.mp4> [pixels, default 960]
 * Needs ffmpeg. do_power() is never called here: the sequence just reports that it has finished. */
#define main mustard_main
#define CANVAS_SYNC() mock_copy_to_surface(canvas)
#include "../src/mustard-ui.c"
#undef main
#include <sys/stat.h>

#define FPS 60

int main(int argc, char **argv)
{
	char cmd[PATH_MAX + 256];
	if (argc < 2) { fprintf(stderr, "usage: power_video <out.mp4> [pixels]\n"); return 1; }
	int px = argc > 2 ? atoi(argv[2]) : 960;
	mock_out_w = mock_out_h = px;
	if (system("rm -rf " ROMS_ROOT "; mkdir -p " ROMS_ROOT "/roms/gb " ROMS_ROOT "/galla")) return 1;
	if (ui_init()) return 1;
	batt_pct = 76; batt_chg = 0; batt_next = 0xffffffffu;

	snprintf(cmd, sizeof(cmd), "ffmpeg -loglevel error -y -f image2pipe -framerate %d -vcodec ppm -i - "
	         "-c:v libx264 -preset slow -crf 14 -pix_fmt yuv420p -movflags +faststart '%s'", FPS, argv[1]);
	FILE *ff = popen(cmd, "w");
	if (!ff) return 1;

	scr = S_MAIN; sp = 0; sel = 0; confirm = 0;
	/* script, in ms: when each press happens */
	enum { T_R1 = 700, T_R2 = 950, T_R3 = 1200, T_DN = 1500, T_A1 = 2700, T_A2 = 4300 };
	int done_at = -1, frame = 0;
	const char *tmp = "/tmp/galla-pv.ppm";
	for (;;) {
		Uint32 ms = (Uint32)((double)frame * 1000.0 / FPS + .5);
		float dt = 1.f / FPS;
		mock_ticks = ms;
		if (!pw_on) {
			if (ms >= T_R1 && ms - 1000 / FPS < T_R1) sel = 1;
			if (ms >= T_R2 && ms - 1000 / FPS < T_R2) sel = 2;
			if (ms >= T_R3 && ms - 1000 / FPS < T_R3) sel = 3;
			if (ms >= T_DN && ms - 1000 / FPS < T_DN) sel = 7;
			if (ms >= T_A1 && ms - 1000 / FPS < T_A1) confirm = 2;          /* what handle_ok() does on Shutdown */
			if (ms >= T_A2 && ms - 1000 / FPS < T_A2) power_begin(ms);       /* A on the confirm box */
		}
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		if (pw_on) {
			if (power_draw(dt, ms / 1000.f, ms) && done_at < 0) done_at = (int)ms;
		} else draw_frame(dt, ms / 1000.f, ms, 0.f);
		mock_dump(tmp);
		FILE *f = fopen(tmp, "rb");
		static unsigned char buf[1 << 20];
		size_t n;
		while ((n = fread(buf, 1, sizeof(buf), f)) > 0) fwrite(buf, 1, n, ff);
		fclose(f);
		frame++;
		if (done_at >= 0 && (int)ms - done_at > 600) break;
	}
	pclose(ff);
	return 0;
}
