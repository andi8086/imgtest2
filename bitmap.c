#include "bitmap.h"

#define STBI_FAILURE_USERMSG
#define STB_IMAGE_IMPLEMENTATION
#include "stb/stb_image.h"


bitmap_t *bitmap_load_from_file(const char *filename)
{
        int x, y, n = 0;

        bitmap_t *b = malloc(sizeof(bitmap_t));
        if (!b) {
                return NULL;
        }
        b->data = stbi_load(filename, &b->width, &b->height, &n, 0);
        if (!b->data) {
                free(b);
                return NULL;
        }
        if (n != 1) {
                free(b->data);
                free(b);
                return NULL;
        }
        return b;
}


void bitmap_free(bitmap_t *bm)
{
        if (bm) {
                free(bm->data);
        }
        free(bm);
}


#define FF_PUSH(x1, x2, y, dy) \
        if (sp - stack < FFSTACKMAX) { \
        *sp = x1; \
        *(sp + 1) = x2; \
        *(sp + 2) = y; \
        *(sp + 3) = dy; \
        sp+=4; }

#define FF_POP(x1, x2, y, dy) \
        if (sp > stack) { \
                sp-=4; \
                x1 = *sp; \
                x2 = *(sp + 1); \
                y = *(sp + 2); \
                dy = *(sp + 3); \
        }

#define FFSTACKMAX 32768

void bitmap_flood_fill(bitmap_t *b, int x, int y, unsigned char c)
{
        int stack[FFSTACKMAX];
        int *sp = stack;
        int max_sp = 0;

        /* original color at x, y, which we will fill */
        unsigned char oc = PIX(b, x, y);
        if (oc == c) {
                return;
        }
        FF_PUSH(x, x, y, 1);
        FF_PUSH(x, x, y + 1, -1);

        int l, x1, x2, dy;
        while (sp > stack) {
                if (sp - stack > max_sp) {
                        max_sp = sp - stack;
                }
                FF_POP(x1, x2, y, dy);
                y += dy; /* Paul had this in the pop function... wtf */

                if (y >= b->height - 1 || y < 0) {
                        continue;
                }

                for (x = x1; PIX(b, x, y) == oc; x--) {
                        if (x <= 0) {
                                break;
                        }
                        PIX(b, x, y) = c;
                }
                if (x >= x1) {
                        goto skip;
                }
                l = x + 1;
                if (l < x1) {
                        FF_PUSH(l, x1 - 1, y, -dy);
                }
                x = x1 + 1;
                do {
                        for (; PIX(b, x, y) == oc; x++) {
                                if (x >= b->width - 1) {
                                        break;
                                }
                                PIX(b, x, y) = c;
                        }
                        FF_PUSH(l, x-1, y, dy);
                        if (x > x2 + 1) {
                                FF_PUSH(x2 + 1, x - 1, y, -dy);
                        }
skip:                   while (++x <= x2 && PIX(b, x, y) != oc) {
                                x++;
                        }
                        l = x;
                } while (x <= x2);
        }
        // printf("Flood fill max stack levels: %d\n", max_sp);
}
