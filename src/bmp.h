#ifndef BMP_H
#define BMP_H

#include "config.h"
#include "list.h"

/* ── BMP header helpers ──────────────────────────────────────────────── */
int  fixLittleEndian(FILE *fp, int offset);  /* read 4-byte LE integer   */
int  findPadding(int imageW, int bpp);

/* ── Altitude look-up from BMP colour map ───────────────────────────── */
int  getZ(FILE *fpXC, co_list_t *head);

/* ── File I/O ─────────────────────────────────────────────────────────  */
void printToTHERM_RES(FILE *fpRES, co_list_t *head);
void copyBMP(FILE *dest, FILE *src);          /* also closes src          */

/* ── Path painting on result.bmp ─────────────────────────────────────── */
void paintPath(FILE *fpRES, co_list_t *path, int pathFound,
               int imageW, int imageH);       /* also closes fpRES        */

#endif /* BMP_H */
