/* road_real.h: the road unit (model/r1road.h of the road thread, copy in road/) behind the lists of r1chip.h.  user = r1_mem: what the program has written into table 4   SPDX-License-Identifier: GPL-3.0-or-later */
#define r1_line rr_line
#define r1_div rr_div
#include "r1road.h"
#undef r1_line
#undef r1_div
typedef struct { uint32_t w[128]; r1_cell c[32]; r1_road r; int32_t cam[8]; } r1_mem;
static void road_cells(r1_mem *m) { int i; for (i = 0; i < 32; i++) { uint32_t a = m->w[64 + 2 * i], b = m->w[65 + 2 * i]; m->c[i] = (r1_cell){(int8_t)a, (int8_t)(a >> 8), (uint8_t)(a >> 16), (uint8_t)(a >> 24), (uint8_t)b, (uint8_t)(b >> 8), (uint8_t)(b >> 16), (uint8_t)(b >> 24)}; } }
/* n objects near to far: s = distance ahead, x, h -> sx, line, clip, ok */
static void road_walk(void *u, int n, const int *s, const int *x, const int *h, int *sx, int *line, int *clip, int *ok) {
	r1_mem *m = (r1_mem *)u; r1_obj o[160]; r1_out q[160]; int i, k; r1_cam v; memcpy(m->cam, m->w, 32); road_cells(m); v.s = m->cam[0] & 0x1FFFF; v.side = m->cam[2]; v.high = m->cam[3]; v.hor = m->cam[4] + 2048; v.yaw = m->cam[5]; v.water = m->cam[6];
	for (i = 0; i < n; i++) o[i] = (r1_obj){v.s + s[i], x[i], h[i]}, ok[i] = 0; k = r1_walk(&m->r, m->c, 32, &v, o, n, q);
	for (i = 0; i < k; i++) { int j = q[i].id, a = q[i].sx + 4 >> 3, b = q[i].line + 3 >> 3; sx[j] = a; line[j] = b; clip[j] = q[i].clip; ok[j] = a >= -2048 && a < 2048 && b >= -512 && b < 512; } }
static int road_line(void *u, int y, uint8_t *q) { r1_mem *m = (r1_mem *)u; road_cells(m); return rr_line(&m->r, y, q); }
#define R1_WALK road_walk
#define R1_ROAD road_line
