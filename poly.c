#include "poly.h"

#include <stdlib.h>
#include <math.h>


poly_t *poly_alloc(void)
{
        poly_t *p = malloc(sizeof(poly_t));
        if (!p) {
                return NULL;
        }
        p->points = malloc(DEFPOINTS * sizeof(point_t));
        if (!p->points) {
                poly_free(p);
                return NULL;
        }
        p->npoints = 0;
        return p;
}


poly_t *poly_grow(poly_t *p)
{
        if (!p || !p->points) {
                return NULL;
        }
        int new_size = (p->npoints + DEFPOINTS) / DEFPOINTS;
        point_t *tmp = p->points;
        p->points = realloc(p->points, new_size * sizeof(point_t));
        if (!p->points) {
                p->points = tmp;
                poly_free(p);
                return NULL;
        }
        return p;
}


poly_t *poly_addv(poly_t *p, int x, int y)
{
        if ((p->npoints + 1) % DEFPOINTS == 0) {
                p = poly_grow(p);
                if (!p) {
                        return NULL;
                }
        }
        p->points[p->npoints].x = x;
        p->points[p->npoints].y = y;
        p->npoints++;
        return p;
}


void poly_free(poly_t *p)
{
        if (p) {
                free(p->points);
        }
        free(p);
}

static int brham4x[] = {0, 1, 2, 3, 3, 4, 4, 4, 3, 3, 2, 1, 0,
                 -1, -2, -3, -3, -4, -4, -4, -3, -3, -2, -1};
static int brham4y[] = {-4, -4, -3, -3, -2, -1, 0, 1, 2, 3, 3, 4,
                 4, 4, 3, 3, 2, 1, 0, -1, -2, -3, -3, -4};


static int circle_count(bitmap_t *m, int mx, int my)
{
        /* count all non-black pixels on the circle line */
        int count = 0;

        for (int i = 0; i < 24; i++) {
                if (PIX(m, mx + brham4x[i], my + brham4y[i])) {
                        count++;
                }
        }
        return count;
}
#define NBRHAM 24
#define VEX_LO ((NBRHAM >> 1) - 2)
#define VEX_HI ((NBRHAM >> 1) + 2)
#define VEX_NONE (NBRHAM >> 1)

poly_t *poly_scan(bitmap_t *m)
{
        poly_t *p = poly_alloc();
        if (!p) {
                return NULL;
        }

        int N = 0;
        /* scan every line until we find a pixel not zero */
        for (int y = 1; y < m->height - 2; y++) {
                for (int x = 1; x < m->width -2; x++) {
                        if (PIX(m, x, y) == 0) {
                                continue;
                        }
                        /* we found a pixel that is leftmost and
                           must be an upper left corner of a poly */
                        int startx = x;
                        int starty = y;

                        /* now follow the edge */
                        int cy = starty;
                        int cx = startx;
                        /* scan box around cx, cy
                        *    -1,-1    0,-1    1,-1
                        *    -1,0    cx,cy    1,0
                        *    -1,1,    0,1     1,1
                        * starting at -1,0 and following the non-black
                        */
                        const int dx[8] = {-1, -1, 0, 1, 1, 1, 0, -1};
                        const int dy[8] = {0, 1, 1, 1, 0, -1, -1, -1};
                        /* trace until we reached the starting point */

                        int lastdir = 7;

                        bool possible_vex = false;
                        bool vex_convex;
                        bool vex_is_better;
                        int tmp;
                        int vex_tmp_x;
                        int vex_tmp_y;
                        int inhibit_vex = 0;
                        do {
                                for (int i = lastdir; i < 8 + lastdir; i++) {
                                        int p = i % 8;
                                        if (PIX(m, cx + dx[p], cy + dy[p])) {
                                                /* one angle clockwise to run
                                                 * against the edge
                                                 * counter-clockwise */
                                                lastdir = (i + 7) % 8;
                                                break;
                                        }
                                }
                                cx += dx[lastdir];
                                cy += dy[lastdir];
                                int test;
                                if (!inhibit_vex) {
                                        test = circle_count(m, cx, cy);
                                } else {
                                        test = VEX_NONE;
                                        inhibit_vex--;
                                }
                                if (possible_vex) {
                                        vex_is_better =
                                                (vex_convex && (test < tmp)) ||
                                                (!vex_convex && (test > tmp));
                                        if (vex_is_better) {
                                                tmp = test;
                                                vex_tmp_x = cx;
                                                vex_tmp_y = cy;
                                        } else {
                                                possible_vex = false;
                                                /* check if last added vertex is
                                                 * too close to the new one */
                                                if (p->npoints) {
                                                        int *lastx = &p->points[p->npoints - 1].x;
                                                        int *lasty = &p->points[p->npoints - 1].y;

                                                        if (fabs(*lastx - vex_tmp_x) < 8 &&
                                                            fabs(*lasty - vex_tmp_y) < 8) {
                                                                /* take (assym) average */
                                                                *lastx += vex_tmp_x;
                                                                *lastx /= 2;
                                                                *lasty += vex_tmp_y;
                                                                *lasty /= 2;

                                                                inhibit_vex = 2;
                                                                continue;
                                                        }
                                                }
                                                p = poly_addv(p, vex_tmp_x, vex_tmp_y);
                                                if (!p) {
                                                        return NULL;
                                                }
                                                inhibit_vex = 2;
                                        }
                                }
                                if (test < VEX_LO || test > VEX_HI) {
                                        vex_convex = test < VEX_LO;
                                        possible_vex = true;
                                        tmp = test;
                                        vex_tmp_x = cx;
                                        vex_tmp_y = cy;
                                }
                                N++;
                        } while (!((startx-cx) == 1 && cy == starty && N != 1));
                        return p;
                }
        }
        poly_free(p);
        return NULL;
}


bool poly_contains(poly_t *p, int x, int y)
{
        int k = 0;
        for (int i = 0; i < p->npoints; i++) {
                /* search vor vectors that cut the scanline */
                int ABx, ACx, ABy, ACy;
                /* current and previous point */
                point_t *pc, *pp;

                if (i == 0) {
                        pp = &p->points[p->npoints-1];
                } else {
                        pp = &p->points[i - 1];
                }
                pc = &p->points[i];

                if (pp->y < y && pc->y >= y) {
                        ABx = pc->x - pp->x;
                        ABy = pc->y - pp->y;
                        ACx = x - pp->x;
                        ACy = y - pp->y;
                } else
                if (pc->y < y && pp->y >= y) {
                        ABx = pp->x - pc->x;
                        ABy = pp->y - pc->y;
                        ACx = x - pc->x;
                        ACy = y - pc->y;
                } else {
                        continue;
                }
                if (ABx*ACy - ABy*ACx < 0) {
                        /* C is on the right of vector */
                        if (pc->y - pp->y < 0) {
                                k--;
                        } else {
                                k++;
                        }
                }
        }
        return k != 0;
}
