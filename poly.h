#ifndef POLY_H
#define POLY_H

#include "bitmap.h"

/* simply define a polygon by an array of edges,
 * where the maximum amount of vertices is dynamically grown
 * by realloc every #DEFPOINTS vertices */
#define DEFPOINTS 256

#pragma pack(push, 1)
typedef struct {
        int x, y;
} point_t;


typedef struct {
        point_t *points;
        int npoints;
} poly_t;
#pragma pack(pop)


poly_t *poly_alloc(void);
poly_t *poly_grow(poly_t *p);
poly_t *poly_addv(poly_t *p, int x, int y);
void poly_free(poly_t *p);
bool poly_contains(poly_t *p, int x, int y);
poly_t *poly_scan(bitmap_t *m);


#endif
