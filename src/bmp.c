#include "bmp.h"

/* ── BMP header helpers ──────────────────────────────────────────────── */

/* Read a 4-byte little-endian integer at the given byte offset. */
int fixLittleEndian(FILE *fp, int offset) {
    unsigned int b[4];
    fseek(fp, offset, SEEK_SET);
    for (int i = 0; i < 4; i++) b[i] = (unsigned int)fgetc(fp);
    return (int)((b[3] << 24) | (b[2] << 16) | (b[1] << 8) | b[0]);
}

/* BMP rows are padded to a multiple of 4 bytes. */
int findPadding(int imageW, int bpp) {
    int mod = (imageW * bpp) % 4;
    return (mod == 0) ? 0 : (4 - mod);
}

/* ── Altitude look-up from BMP colour map ───────────────────────────── */

static int isMatch(int a, int b) {
    return abs(a - b) <= COLOR_BAR_DEV;
}

/* Returns the altitude (metres) matching the given RGB, or -1 if unknown. */
static int convertRGBtoHeight(int R, int G, int B) {
    static const RGBH table[ALTITUDE_BANDS] = {
        {119,  70, 113,  300},
        {199,  98, 189,  600},
        {165, 152, 189,  900},
        {129, 213, 255, 1200},
        { 52, 134, 255, 1500},
        { 51,  93, 125, 1800},
        { 53, 138,  51, 2100},
        { 93, 215,  93, 2400},
        {177, 255, 131, 2700},
    };
    for (int i = 0; i < ALTITUDE_BANDS; i++)
        if (isMatch(R, table[i].R) && isMatch(G, table[i].G) && isMatch(B, table[i].B))
            return table[i].H;
    return -1;
}

/* Reads altitude from XC.bmp for every node in the list.
   Returns 0 on success, -1 if any pixel colour is unrecognised. */
int getZ(FILE *fpXC, co_list_t *head) {
    int imageW   = fixLittleEndian(fpXC, 18);
    int padding  = findPadding(imageW, 3);
    int offset   = 54;  /* standard BMP pixel-data offset */

    while (head != NULL) {
        int pixX = (int)floor(head->co.x / 100.0);
        int pixY = (int)floor(head->co.y / 100.0);
        int skip = (imageW * 3 + padding) * pixY + pixX * 3;

        fseek(fpXC, offset + skip, SEEK_SET);
        int B = fgetc(fpXC);   /* BMP stores pixels as BGR */
        int G = fgetc(fpXC);
        int R = fgetc(fpXC);
        int H = convertRGBtoHeight(R, G, B);

        if (H == -1) {
            printf("Error recognising (%d,%d) — altitude unknown\n",
                   head->co.x, head->co.y);
            return -1;
        }
        head->co.z = H;
        head = head->nextTherm;
    }
    return 0;
}

/* ── File I/O ─────────────────────────────────────────────────────────  */

void printToTHERM_RES(FILE *fpRES, co_list_t *head) {
    while (head != NULL) {
        fprintf(fpRES, "%d,%d,%d\n", head->co.x, head->co.y, head->co.z);
        head = head->nextTherm;
    }
}

/* Copies every byte from src to dest, then closes src. */
void copyBMP(FILE *dest, FILE *src) {
    int c;
    fseek(src, 0, SEEK_SET);
    while ((c = fgetc(src)) != EOF)
        fputc(c, dest);
    fclose(src);
}

/* ── Path painting on result.bmp ─────────────────────────────────────── */

static void setWhitePixel(FILE *fp, int x, int y, int imageW, int padding) {
    int pixX = (int)floor(x / 100.0);
    int pixY = (int)floor(y / 100.0);
    int skip = (imageW * 3 + padding) * pixY + pixX * 3 + 54;
    fseek(fp, skip, SEEK_SET);
    fputc(0xff, fp); fputc(0xff, fp); fputc(0xff, fp);
}

/* Paints a 7-pixel red + marker centred on (x, y). */
static void paintRedPlus(FILE *fp, int imageW, int padding, int x, int y) {
    int pixX = (int)floor(x / 100.0);
    int pixY = (int)floor(y / 100.0);

    for (int i = -3; i <= 3; i++) {
        int skip = (imageW * 3 + padding) * pixY + (pixX + i) * 3 + 54;
        fseek(fp, skip, SEEK_SET);
        fputc(0x00, fp); fputc(0x00, fp); fputc(0xff, fp);
    }
    for (int i = -3; i <= 3; i++) {
        int skip = (imageW * 3 + padding) * (pixY + i) + pixX * 3 + 54;
        fseek(fp, skip, SEEK_SET);
        fputc(0x00, fp); fputc(0x00, fp); fputc(0xff, fp);
    }
}

/* Sorts the two endpoints so we always iterate in the axis-of-travel direction. */
static void orderEndpoints(co_list_t *a, co_list_t *b,
                            int *x0, int *y0, int *x1, int *y1, char axis) {
    int aVal = (axis == 'x') ? a->co.x : a->co.y;
    int bVal = (axis == 'x') ? b->co.x : b->co.y;
    if (aVal <= bVal) {
        *x0 = a->co.x; *y0 = a->co.y;
        *x1 = b->co.x; *y1 = b->co.y;
    } else {
        *x0 = b->co.x; *y0 = b->co.y;
        *x1 = a->co.x; *y1 = a->co.y;
    }
}

static void paintWhiteLine(FILE *fp, co_list_t *a, co_list_t *b,
                            int imageW, int padding) {
    if (a == NULL || b == NULL) return;

    float diffX = (float)(b->co.x - a->co.x);
    float diffY = (float)(b->co.y - a->co.y);
    int x0, y0, x1, y1;

    /* Drive iteration along whichever axis has the larger span. */
    float slopeXY = (diffX != 0) ? diffY / diffX : (float)INT_MAX;

    if (slopeXY >= -1.0f && slopeXY <= 1.0f) {
        orderEndpoints(a, b, &x0, &y0, &x1, &y1, 'x');
        for (int x = x0; x < x1; x += 100) {
            int y = (int)(y0 + slopeXY * (x - x0));
            setWhitePixel(fp, x, y, imageW, padding);
        }
    } else {
        float slopeYX = (diffY != 0) ? diffX / diffY : (float)INT_MAX;
        orderEndpoints(a, b, &x0, &y0, &x1, &y1, 'y');
        for (int y = y0; y < y1; y += 100) {
            int x = (int)(x0 + slopeYX * (y - y0));
            setWhitePixel(fp, x, y, imageW, padding);
        }
    }
}

/* Paints the flight path onto fpRES, then closes fpRES. */
void paintPath(FILE *fpRES, co_list_t *path, int pathFound,
               int imageW, int imageH) {
    int bpp     = 3;
    int padding = findPadding(imageW, bpp);
    (void)imageH;  /* reserved for future bounds-checking */

    if (pathFound != 0) {
        /* Path not found — just mark the start point in red. */
        paintRedPlus(fpRES, imageW, padding, path->co.x, path->co.y);
    } else {
        /* Walk to end, then paint backward through previous pointers. */
        while (path->nextTherm != NULL) path = path->nextTherm;
        while (path->previous != NULL) {
            paintRedPlus(fpRES, imageW, padding, path->co.x, path->co.y);
            paintWhiteLine(fpRES, path, path->previous, imageW, padding);
            path = path->previous;
        }
        paintRedPlus(fpRES, imageW, padding, path->co.x, path->co.y);
    }
    fclose(fpRES);
}
