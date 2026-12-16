/*
 * mustard-icons.h - procedural line icons for the Mustard launcher.
 *
 * Icons are described as stroked polylines in a unit square and rasterised
 * with an anti-aliased distance field, so no image assets or SVG support are
 * needed on the target. Pure C: no SDL here (also lets it be tested on a PC).
 */
#ifndef MUSTARD_ICONS_H
#define MUSTARD_ICONS_H

#include <math.h>
#include <string.h>

enum {
	ICON_PLAY, ICON_STAR, ICON_HISTORY, ICON_APPS,
	ICON_INFO, ICON_GEAR, ICON_REBOOT, ICON_POWER,
	ICON_COUNT
};

#define ICON_MAXSEG 640

typedef struct { float x0, y0, x1, y1; } IconSeg;

static IconSeg icon_sg[ICON_MAXSEG];
static int icon_nsg;

static void ic_seg(float x0, float y0, float x1, float y1)
{
	if (icon_nsg < ICON_MAXSEG) {
		IconSeg s = { x0, y0, x1, y1 };
		icon_sg[icon_nsg++] = s;
	}
}

static void ic_poly(const float *p, int n, int closed)
{
	for (int i = 0; i + 1 < n; i++)
		ic_seg(p[i * 2], p[i * 2 + 1], p[i * 2 + 2], p[i * 2 + 3]);
	if (closed && n > 2)
		ic_seg(p[(n - 1) * 2], p[(n - 1) * 2 + 1], p[0], p[1]);
}

static void ic_rect(float x0, float y0, float x1, float y1)
{
	float p[8] = { x0, y0, x1, y0, x1, y1, x0, y1 };
	ic_poly(p, 4, 1);
}

/* degrees, y axis points down (so +angle runs clockwise on screen) */
static void ic_arc(float cx, float cy, float r, float a0, float a1)
{
	int n = (int)ceilf(fabsf(a1 - a0) / 5.f);
	if (n < 1) n = 1;
	float px = cx + r * cosf(a0 * (float)M_PI / 180.f);
	float py = cy + r * sinf(a0 * (float)M_PI / 180.f);
	for (int i = 1; i <= n; i++) {
		float a = (a0 + (a1 - a0) * i / n) * (float)M_PI / 180.f;
		float x = cx + r * cosf(a), y = cy + r * sinf(a);
		ic_seg(px, py, x, y);
		px = x; py = y;
	}
}

/* arrow head with its tip at (px,py) travelling in direction (dx,dy) */
static void ic_head(float px, float py, float dx, float dy, float len)
{
	float a = atan2f(dy, dx) + (float)M_PI;
	for (int s = -1; s <= 1; s += 2) {
		float b = a + s * 0.66f;
		ic_seg(px, py, px + cosf(b) * len, py + sinf(b) * len);
	}
}

static void icon_build(int id)
{
	const float D = (float)M_PI / 180.f;
	icon_nsg = 0;
	switch (id) {
	case ICON_PLAY: {
		float p[6] = { 0.30f, 0.16f, 0.30f, 0.84f, 0.82f, 0.50f };
		ic_poly(p, 3, 1);
		break;
	}
	case ICON_STAR: {
		float p[20];
		for (int i = 0; i < 10; i++) {
			float r = (i & 1) ? 0.19f : 0.41f;
			float a = (-90.f + i * 36.f) * D;
			p[i * 2] = 0.5f + r * cosf(a);
			p[i * 2 + 1] = 0.55f + r * sinf(a);
		}
		ic_poly(p, 10, 1);
		break;
	}
	case ICON_HISTORY: {
		float cx = 0.5f, cy = 0.54f, r = 0.34f, a0 = 225.f;
		ic_arc(cx, cy, r, a0, a0 + 290.f);
		/* arrow head at the start of the arc, pointing back along it */
		float px = cx + r * cosf(a0 * D), py = cy + r * sinf(a0 * D);
		ic_head(px, py, sinf(a0 * D), -cosf(a0 * D), 0.15f);
		ic_seg(0.5f, 0.36f, 0.5f, 0.54f);
		ic_seg(0.5f, 0.54f, 0.64f, 0.54f);
		break;
	}
	case ICON_APPS:
		ic_rect(0.12f, 0.14f, 0.40f, 0.42f);
		ic_rect(0.12f, 0.58f, 0.40f, 0.86f);
		ic_rect(0.58f, 0.58f, 0.86f, 0.86f);
		ic_seg(0.72f, 0.12f, 0.72f, 0.44f);
		ic_seg(0.56f, 0.28f, 0.88f, 0.28f);
		break;
	case ICON_INFO:
		ic_arc(0.5f, 0.5f, 0.41f, 0.f, 360.f);
		ic_seg(0.5f, 0.28f, 0.5f, 0.29f);
		ic_seg(0.5f, 0.45f, 0.5f, 0.73f);
		break;
	case ICON_GEAR: {
		float p[8 * 5 * 2];
		int n = 0;
		const float rin = 0.31f, rout = 0.42f;
		for (int k = 0; k < 8; k++) {
			float a = k * 45.f;
			float ang[5] = { a - 11.f, a - 7.f, a + 7.f, a + 11.f, a + 22.5f };
			float rad[5] = { rin, rout, rout, rin, rin };
			for (int j = 0; j < 5; j++) {
				p[n * 2] = 0.5f + rad[j] * cosf(ang[j] * D);
				p[n * 2 + 1] = 0.5f + rad[j] * sinf(ang[j] * D);
				n++;
			}
		}
		ic_poly(p, n, 1);
		ic_arc(0.5f, 0.5f, 0.13f, 0.f, 360.f);
		break;
	}
	case ICON_REBOOT: {
		float cx = 0.5f, cy = 0.52f, r = 0.36f, a1 = 250.f;
		ic_arc(cx, cy, r, -30.f, a1);
		/* head at the end of the arc, travelling clockwise */
		float px = cx + r * cosf(a1 * D), py = cy + r * sinf(a1 * D);
		ic_head(px, py, -sinf(a1 * D), cosf(a1 * D), 0.16f);
		break;
	}
	case ICON_POWER:
		ic_arc(0.5f, 0.54f, 0.34f, -50.f, 230.f);
		ic_seg(0.5f, 0.10f, 0.5f, 0.52f);
		break;
	}
}

/* Writes size*size alpha values (0..255). Strokes are white-on-transparent. */
static void icon_raster(int id, int size, unsigned char *alpha)
{
	float stroke = 0.075f * size;
	icon_build(id);
	for (int i = 0; i < icon_nsg; i++) {
		icon_sg[i].x0 *= size; icon_sg[i].y0 *= size;
		icon_sg[i].x1 *= size; icon_sg[i].y1 *= size;
	}
	for (int y = 0; y < size; y++)
		for (int x = 0; x < size; x++) {
			float px = x + 0.5f, py = y + 0.5f, best = 1e9f;
			for (int i = 0; i < icon_nsg; i++) {
				const IconSeg *s = &icon_sg[i];
				float vx = s->x1 - s->x0, vy = s->y1 - s->y0;
				float wx = px - s->x0, wy = py - s->y0;
				float l2 = vx * vx + vy * vy;
				float t = l2 > 1e-6f ? (wx * vx + wy * vy) / l2 : 0.f;
				if (t < 0.f) t = 0.f; else if (t > 1.f) t = 1.f;
				float dx = wx - vx * t, dy = wy - vy * t;
				float d2 = dx * dx + dy * dy;
				if (d2 < best) best = d2;
			}
			float a = stroke * 0.5f - sqrtf(best) + 0.5f;
			a = a < 0.f ? 0.f : a > 1.f ? 1.f : a;
			alpha[y * size + x] = (unsigned char)(a * 255.f + 0.5f);
		}
}

#endif
