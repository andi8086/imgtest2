#ifndef BITMAP_H
#define BITMAP_H


/* monochrome bitmap data, 1 channel 8-bit, for simplicity */
typedef struct {
        unsigned char *data;
        int width;
        int height;
} bitmap_t;

#define PIX(b, x, y) (b)->data[(b)->width*(y) + (x)]

bitmap_t *bitmap_load_from_file(const char *filename);
void bitmap_free(bitmap_t *bm);
void bitmap_flood_fill(bitmap_t *b, int x, int y, unsigned char c);

#endif
