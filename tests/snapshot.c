/* Renders every launcher screen to PPM using the SDL stand-in in mock/.
 *   ./run.sh <outdir>
 * The launcher source is #included so the harness can poke its state directly. */
#define main mustard_main
#define SSH_BIN "/tmp/galla-test-ssh"   /* stub below: the real helper only exists on the device */
#include "../src/mustard-ui.c"
#undef main
#include <sys/stat.h>

static const char *OUT;

static void settle(int frames)
{
	for (int i = 0; i < frames; i++) {
		mock_ticks += 50;
		sel_since = sel_since ? sel_since : mock_ticks;
		draw_background(0, 0);   /* (cheap) keep embers moving */
		SDL_SetRenderDrawColor(ren, 0, 0, 0, 255);
		SDL_RenderClear(ren);
		draw_frame(0.05f, mock_ticks / 1000.f, mock_ticks, 0.f);
	}
}

static void snap(const char *name, int frames)
{
	sel_plays = is_game_list() && nitems && items[sel].ref >= 0 ? plays_for(games[items[sel].ref].path) : 0;   /* same guard as main() */
	char p[512];
	settle(frames);
	snprintf(p, sizeof(p), "%s/%s.ppm", OUT, name);
	mock_dump(p);
}

static void touch(const char *path, const char *data)
{
	FILE *f = fopen(path, "w");
	if (f) { fputs(data, f); fclose(f); }
}

static void make_cover_at(const char *p)
{
	FILE *f = fopen(p, "wb");
	fprintf(f, "P6\n160 144\n255\n");              /* test pattern, not a real PNG */
	for (int y = 0; y < 144; y++)
		for (int x = 0; x < 160; x++) {
			unsigned char c[3] = { (unsigned char)(x * 255 / 160), (unsigned char)(y * 255 / 144), (unsigned char)(((x / 16 + y / 16) & 1) * 200) };
			fwrite(c, 1, 3, f);
		}
	fclose(f);
}

static void make_cover(const char *stem)
{
	char p[PATH_MAX];
	snprintf(p, sizeof(p), COVER_DIR "/%s.png", stem);
	make_cover_at(p);
}

int main(int argc, char **argv)
{
	cover_async = 0;   /* tests draw one frame per screen: decode covers inline instead of on the worker thread */
	static const char *names[] = {
		"Sonic Pocket Adventure (World).ngc", "Pac-Man (World).ngc", "Metal Slug 1st Mission (USA, Europe).ngc",
		"Card Fighters' Clash - SNK Version (USA).ngc",
		"SNK vs. Capcom - Card Fighters' Clash 2 Expand Edition (USA).ngc",
		"Pok\xC3\xA9mon Puzzle.ngp", "King of Fighters R-2 (World).ngc", "Dark Arms - Beast Buster 1999.ngp",
		"Faselei!.ngc", "Puyo Pop.ngc", "Neo Turf Masters.ngp", "Samurai Shodown! 2.ngc",
		"Fatal Fury - First Contact.ngc", "Bust-A-Move Pocket.ngc", "Melon-chan no Seichou Nikki.ngc",
		"Tetris (World).gb", "Super Mario Land (World).gb", "Pokemon - Crystal Version (USA).gbc",
	};
	char cmd[PATH_MAX + 64], p[PATH_MAX];
	if (argc < 2) { fprintf(stderr, "usage: snapshot <outdir>\n"); return 1; }
	OUT = argv[1];
	mkdir(OUT, 0755);
	snprintf(cmd, sizeof(cmd), "rm -rf " ROMS_ROOT "; mkdir -p " ROMS_ROOT "/roms/ngp " ROMS_ROOT "/roms/ngpc " ROMS_ROOT "/roms/gb " ROMS_ROOT "/roms/gbc " ROMS_ROOT "/galla/covers " ROMS_ROOT "/artwork/gb " ROMS_ROOT "/galla/apps");
	if (system(cmd)) return 1;
	for (unsigned i = 0; i < sizeof(names) / sizeof(*names); i++) {
		snprintf(p, sizeof(p), ROMS_ROOT "/roms/%s/%s", strstr(names[i], ".ngp") ? "ngp" : strstr(names[i], ".gbc") ? "gbc" : strstr(names[i], ".gb") ? "gb" : "ngpc", names[i]);
		touch(p, "x");
	}
	touch(ROMS_ROOT "/galla/apps/File Manager.sh", "");
	touch(ROMS_ROOT "/galla/apps/WiFi Setup.sh", "");
	make_cover("Sonic Pocket Adventure (World)");
	make_cover_at(ROMS_ROOT "/artwork/gb/Super Mario Land (World).gb.png");   /* mirrors roms/gb/Super Mario Land (World).gb, extension kept */
	make_cover("Pac-Man (World)");
	snprintf(p, sizeof(p), "%s", ROMS_ROOT "/roms/ngpc/Pac-Man (World).ngc");
	{
		char buf[PATH_MAX * 3];
		snprintf(buf, sizeof(buf), "%s\n%s/roms/ngpc/Sonic Pocket Adventure (World).ngc\n", p, ROMS_ROOT);
		touch(FAV_FILE, buf);
		snprintf(buf, sizeof(buf), "%s\n%s/roms/ngpc/Sonic Pocket Adventure (World).ngc\n%s/roms/ngpc/Metal Slug 1st Mission (USA, Europe).ngc\n", p, ROMS_ROOT, ROMS_ROOT);
		touch(HIST_FILE, buf);
		snprintf(buf, sizeof(buf), "3\t%s\n7\t%s/roms/ngpc/Sonic Pocket Adventure (World).ngc\n1\t%s/roms/ngpc/Metal Slug 1st Mission (USA, Europe).ngc\n", p, ROMS_ROOT, ROMS_ROOT);
		touch(ACT_FILE, buf);
	}

	if (ui_init()) return 1;
	batt_pct = 76; batt_chg = 0; batt_next = 0xffffffffu;

	for (int i = 0; i < 8; i++) {
		char n[32];
		sel = i; settle(12);
		snprintf(n, sizeof(n), "main%d", i);
		snap(n, 10);
	}
	sel = 0; main_sel = 0;
	bdir[0] = 0; snprintf(bdir, sizeof(bdir), "%s", ROMS_TOP); bdepth = 0; enter(S_BROWSE, 0); snap("games_root", 12);
	scr = S_MAIN; sp = 0;
	sel = 0; enter(S_GAMES, SYS_ALL); snap("games_all", 12);
	sel = 0; sel = 4; build(); sel_since = mock_ticks; snap("games_long_marquee_start", 3);
	mock_ticks += 3000; snap("games_long_marquee_mid", 1);
	sel = 8; scroll_pos = 0; snap("games_scrolled", 20);
	sel = 14; snap("games_end", 20);
	sp = 0; scr = S_MAIN; enter(S_GAMES, sys_index("ngp")); snap("games_ngp", 12);
	sp = 0; scr = S_MAIN; enter(S_GAMES, sys_index("gb")); snap("games_gb", 12);
	scr = S_MAIN; sp = 0; enter(S_FAVS, 0); snap("favs", 12);
	scr = S_MAIN; sp = 0; enter(S_HIST, 0); snap("history", 12);
	scr = S_MAIN; sp = 0; enter(S_APPS, 0); snap("apps", 12);
	scr = S_MAIN; sp = 0; enter(S_COREINST, 0); snap("coreinst", 12);
	scr = S_MAIN; sp = 0; enter(S_INFO, 0); snap("info", 12);
	scr = S_MAIN; sp = 0; enter(S_ACTIVITY, 0); snap("activity", 12);
	scr = S_MAIN; sp = 0; enter(S_SHOTS, 0); snap("shots_empty", 12);
	scr = S_MAIN; sp = 0; enter(S_SPACE, 0); snap("space", 12);
	scr = S_MAIN; sp = 0; enter(S_DETAILS, 0); snap("details", 12);
	scr = S_MAIN; sp = 0; enter(S_CREDITS, 0); snap("credits", 12);
	scr = S_MAIN; sp = 0; enter(S_THIRD, 0); snap("third", 12);
	scr = S_MAIN; sp = 0; enter(S_CONFIG, 0); sel = 3; snap("config", 12);
	sel = 9; snap("config_check_for_updates", 12);
	update_dialog = 2; update_choice = 0; update_prerelease = 1;
	snprintf(update_version, sizeof(update_version), "1.2.3-beta1");
	snprintf(update_title, sizeof(update_title), "GallaOS 1.2.3-beta1");
	snap("update_available_prerelease", 12); update_dialog = 0;
	update_dialog = 3; snap("update_none", 12); update_dialog = 0;
	scr = S_CONFIG; enter(S_CFGPAGE, 3); snap("cfgpage", 12);
	/* Emulators > Core loader: the first row; either arrow switches RetroArch <-> Gallium, saved in ROMS:/galla/loader (galla-session reads it) */
	unlink(GALLA_DIR "/loader"); loader_gallium = -1;
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, 3); sel = 0;
	if (strcmp(items[0].label, "Core loader") || items[0].ref != EMU_LOADER_REF || loader_is_gallium()) { puts("loader: FAIL first row / default"); return 1; }
	emu_adjust(1); snap("emulators_gallium", 12);
	{ char v[16] = ""; read_file(GALLA_DIR "/loader", v, sizeof(v)); v[strcspn(v, "\r\n")] = 0;
	  if (!strcmp(v, "gallium") && loader_is_gallium() && sel == 0) puts("loader: gallium ok"); else { printf("loader: FAIL (%s)\n", v); return 1; } }
	emu_open(EMU_LOADER_REF);                          /* A on the row switches it back */
	{ char v[16] = ""; read_file(GALLA_DIR "/loader", v, sizeof(v)); v[strcspn(v, "\r\n")] = 0;
	  if (!strcmp(v, "retroarch") && !loader_is_gallium()) puts("loader: retroarch ok"); else { printf("loader: FAIL back (%s)\n", v); return 1; } }
	/* Configuration > Power: the power button sleeps by default, and can be switched off (the galla-power daemon reads the file) */
	unlink(GALLA_DIR "/powerbtn");
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, 4); snap("power_page_sleep", 12);
	powerbtn_toggle(); build(); snap("power_page_off", 12);
	{ char v[16] = ""; read_file(GALLA_DIR "/powerbtn", v, sizeof(v)); v[strcspn(v, "\r\n")] = 0;
	  if (!strcmp(v, "Off") && !powerbtn_on()) puts("powerbtn: off ok"); else { printf("powerbtn: FAIL (%s)\n", v); return 1; } }
	powerbtn_toggle(); if (powerbtn_on()) puts("powerbtn: sleep ok"); else { puts("powerbtn: FAIL toggle back"); return 1; }
	/* Power > Auto-sleep after idle: Never by default, steps through the presets and wraps (the galla-power daemon reads the file) */
	unlink(GALLA_DIR "/autosleep");
	build(); snap("power_page_autosleep_never", 12);
	{ int seq[] = { 60, 120, 300, 600, 900, 1800, 0 }, ok = autosleep_get() == 0;
	  for (int i = 0; ok && i < 7; i++) { power_change(1, 1); ok = autosleep_get() == seq[i]; }
	  power_change(1, -1); ok = ok && autosleep_get() == 1800;                       /* Left from Never wraps to the longest */
	  power_change(1, -1); ok = ok && autosleep_get() == 900;
	  build(); snap("power_page_autosleep_15min", 12);
	  { FILE *f = fopen(GALLA_DIR "/autosleep", "w"); if (f) { fputs("200\n", f); fclose(f); } }   /* hand-edited, between presets */
	  { char l[48]; autosleep_label(l, sizeof(l)); ok = ok && !strcmp(l, "3 min 20 sec"); }
	  power_change(1, 1); ok = ok && autosleep_get() == 300;
	  { FILE *f = fopen(GALLA_DIR "/autosleep", "w"); if (f) { fputs("200\n", f); fclose(f); } }
	  power_change(1, -1); ok = ok && autosleep_get() == 120;
	  { FILE *f = fopen(GALLA_DIR "/autosleep", "w"); if (f) { fputs("3\n", f); fclose(f); } }   /* below the minimum: counts as Never */
	  ok = ok && autosleep_get() == 0;
	  power_change(1, 1); ok = ok && autosleep_get() == 60;
	  power_change(0, 1); ok = ok && autosleep_get() == 60 && !powerbtn_on();         /* row 0 is still the power button */
	  power_change(0, 1);
	  unlink(GALLA_DIR "/autosleep");
	  if (ok) puts("autosleep: ok"); else { puts("autosleep: FAIL"); return 1; } }
	scr = S_CONFIG; sp = 1;
	/* Customisation: boot / power-off animation switches (default On, saved as On/Off) */
	remove(BOOTANIM_FILE); remove(POWERANIM_FILE);
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, 1); sel = nitems - 2; snap("customisation_anim_on", 12);
	custom_step(7, 1); custom_step(8, 1); build(); sel = nitems - 2; snap("customisation_anim_off", 12);
	{ char v[16]; int ok = !read_file(BOOTANIM_FILE, v, sizeof(v)) && !strncmp(v, "Off", 3) && !anim_load(BOOTANIM_FILE) && !anim_load(POWERANIM_FILE) && !boot_anim_on && !power_anim_on;
	  custom_step(7, 1); ok = ok && anim_load(BOOTANIM_FILE) && boot_anim_on && !anim_load(POWERANIM_FILE);
	  fprintf(stderr, "anim settings: %s\n", ok ? "ok" : "FAILED"); if (!ok) return 1; }
	custom_step(7, 1); custom_step(8, 1); custom_step(8, 1); remove(BOOTANIM_FILE); remove(POWERANIM_FILE); boot_anim_on = power_anim_on = 1;
	scr = S_CONFIG; sp = 0; sel = 0;
	snprintf(wst, sizeof(wst), "connected"); snprintf(wssid, sizeof(wssid), "HomeNet"); snprintf(wip, sizeof(wip), "192.168.1.42");
	{ FILE *f = fopen("/tmp/galla-test-ssh", "w"); if (f) { fputs("#!/bin/sh\n[ \"$1\" = status ] && printf 'off\\t0\\t\\n'\nexit 0\n", f); fclose(f); chmod("/tmp/galla-test-ssh", 0755); } }
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, 2); snap("wifi_page", 12);
	/* SSH rows: no password yet, then on with a password and the Wi-Fi address */
	ssh_toggle(); snap("ssh_needs_password", 4); notice[0][0] = 0;
	snprintf(sshst, sizeof(sshst), "on"); snprintf(sship, sizeof(sship), "192.168.1.42"); sshpass = 1; build(); snap("ssh_on", 12);
	sshpass = 0; snprintf(sshst, sizeof(sshst), "off"); sship[0] = 0; build();
	nwnets = 3;
	snprintf(wnets[0].ssid, sizeof(wnets[0].ssid), "HomeNet");   wnets[0].sig = -45; wnets[0].secure = 1;
	snprintf(wnets[1].ssid, sizeof(wnets[1].ssid), "CoffeeShop"); wnets[1].sig = -70; wnets[1].secure = 0;
	snprintf(wnets[2].ssid, sizeof(wnets[2].ssid), "Neighbour 5G"); wnets[2].sig = -82; wnets[2].secure = 1;
	enter(S_WIFI, 0); snap("wifi_list", 12);
	/* OSK: masked password, revealed, too short, both symbol pages */
	wifi_pick(0); osk_insert_text("hunter2!"); snap("wifi_password_typing", 2); snap("wifi_password", 16);
	osk_input(A_NONE, kmap[M_R2]); snap("wifi_password_shown", 4);
	osk_close(); wifi_pick(0); osk_insert_text("abc"); osk.r = 4; osk.c = OSK_DONE; osk_input(A_OK, -1); snap("wifi_password_short", 4);
	osk_input(A_NONE, kmap[M_Y]); snap("osk_symbols", 12);
	osk_input(A_NONE, BTN_SEL_CODE); snap("osk_symbols2", 4);
	osk_close();
	wpid = 1; wkind = WK_SCAN; snap("wifi_busy", 12); wpid = 0;
	snprintf(bst, sizeof(bst), "on"); bcount = 1; snprintf(bname, sizeof(bname), "Xbox Controller");
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, CFG_BT); snap("bluetooth_page", 12);
	nbdevs = 2;
	snprintf(bdevs[0].mac, 18, "AA:BB:CC:DD:EE:01"); snprintf(bdevs[0].name, 48, "Xbox Controller"); bdevs[0].paired = bdevs[0].conn = 1;
	snprintf(bdevs[1].mac, 18, "AA:BB:CC:DD:EE:02"); snprintf(bdevs[1].name, 48, "8BitDo Pro 2"); bdevs[1].paired = 1; bdevs[1].conn = 0;
	enter(S_BTLIST, 0); snap("bluetooth_paired", 12);
	bdevs[0].paired = bdevs[1].paired = 0; sp = 2; scr = S_CFGPAGE; ctx = CFG_BT; enter(S_BTLIST, 1); snap("bluetooth_scan", 12);
	wpid = 1; wkind = WK_BTPAIR; snap("bluetooth_busy", 12); wpid = 0;
	/* Configuration > Scraper: no key yet, key + systems chosen, running, finished, the key keyboard and the systems list */
	remove(SCRAPER_CFG);
	scr = S_CONFIG; sp = 1; enter(S_CFGPAGE, CFG_SCRAPER); snap("scraper_page_empty", 12);
	{ FILE *cf = fopen(SCRAPER_CFG, "w"); if (cf) { fprintf(cf, "key=0123456789abcdef0123456789abcdef\nsystems=gb gba\n"); fclose(cf); } }
	sp = 1; scr = S_CONFIG; enter(S_CFGPAGE, CFG_SCRAPER); snap("scraper_page_ready", 12);
	enter(S_SCRSYS, 0); snap("scraper_systems", 12); go_back();
	spid = 1; snprintf(sc_state, sizeof(sc_state), "running"); sc_done = 12; sc_total = 340; sc_saved = 9; sc_missing = 3;
	snprintf(sc_cur, sizeof(sc_cur), "Super Mario 64"); build(); snap("scraper_running", 12); spid = 0;
	snprintf(sc_state, sizeof(sc_state), "done"); sc_cur[0] = 0; sc_saved = 301; sc_missing = 39; build(); snap("scraper_done", 12);
	sc_cfg_ok(0); snap("scraper_key_keyboard", 12);
	osk_insert_text("0123456789abcdef0123456789abcdef"); for (int i = 0; i < 6; i++) osk_input(A_NONE, kmap[M_L]); snap("scraper_key_long", 12);
	osk_close();
	{ FILE *cf = fopen(SCRAPER_CFG, "w"); if (cf) { fprintf(cf, "source=libretro\nsystems=\n"); fclose(cf); } }
	sp = 1; scr = S_CONFIG; enter(S_CFGPAGE, CFG_SCRAPER); snap("scraper_page_libretro", 12);
	sc_src = 2; build(); snap("scraper_page_launchbox", 12);
	snprintf(bst, sizeof(bst), "off"); bcount = 0; nbdevs = 0;
	snprintf(wst, sizeof(wst), "off"); wssid[0] = wip[0] = 0; nwnets = 0; sp = 0;
	scr = S_MAIN; sp = 0; enter(S_TESTER, 0);
	held[BTN_DPAD_UP] = held[BTN_A_CODE] = held[BTN_L_CODE] = held[BTN_STA_CODE] = 1;
	snap("tester", 12);
	scr = S_MAIN; sp = 0; sel = 6; confirm = 1; snap("confirm_reboot", 12);
	confirm = 2; sel = 7; snap("confirm_shutdown", 12);
	mapping = 1; map_step = 3; snprintf(map_msg, sizeof(map_msg), "Already used for A"); snap("mapper", 12); mapping = 0;
	/* OSK on the rename box of the options menu (autocap: the next letter is a capital) */
	confirm = 0; scr = S_MAIN; sp = 0; sel = 0; enter(S_GAMES, SYS_ALL); opt_begin(games[0].path, 0); snap("options_menu", 12);
	opt_input(A_OK, -1); snap("osk_rename_slide", 2); snap("osk_rename", 12);
	osk_close(); opt_close();
	/* empty states */
	confirm = 0; scr = S_MAIN; sp = 0;
	if (system("rm -f " FAV_FILE)) return 1;
	enter(S_FAVS, 0); snap("favs_empty", 12);
	return 0;
}
