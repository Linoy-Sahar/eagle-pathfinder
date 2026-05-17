#ifndef CONFIG_H
#define CONFIG_H

#include <stdio.h>
#include <stdlib.h>
#include <math.h>
#include <string.h>
#include <limits.h>
#include <errno.h>

/* ── Flight physics ───────────────────────────────────────────────────── */
#define EAGLE_SPEED      36.0f   /* horizontal glide speed (m/s)           */
#define GLIDE_RATIO      10.0f   /* horizontal metres per metre of descent */
#define THERMAL_CLIMB     5.0f   /* climb rate inside a thermal (m/s)      */

/* ── Map / altitude constants (metres) ───────────────────────────────── */
#define ALT_MIN           300
#define ALT_MAX          2700
#define ALTITUDE_BANDS      9

#define GROUND            300   /* minimum safe altitude above sea level   */
#define T_BASE            100   /* min height above ground to enter thermal*/

#define START_ALT_MIN     600   /* user start-altitude lower bound         */
#define START_ALT_MAX    1000   /* user start-altitude upper bound         */

/* ── BMP colour-matching tolerance (per R/G/B channel) ───────────────── */
#define COLOR_BAR_DEV      35

/* ── Data-file paths (relative to the project root) ──────────────────── */
#define FILE_THERM       "data/therm.txt"
#define FILE_THERM_RES   "data/therm_res.txt"
#define FILE_XC_BMP      "data/XC.bmp"
#define FILE_PATH        "data/path.txt"
#define FILE_RESULT_BMP  "data/result.bmp"

/* ── Types ────────────────────────────────────────────────────────────── */

typedef struct {
    int x, y, z;
} co_t;

typedef struct therm {
    co_t          co;
    int           time;
    int           distance;       /* glide radius from this node            */
    int           distance100;    /* glide radius with T_BASE safety margin */
    int           inShortestPath;
    struct therm *previous;
    struct therm *nextTherm;
} co_list_t;

typedef struct {
    int R, G, B, H;
} RGBH;

typedef struct thePhase {
    int              up;       /* 1 = climbing, 0 = gliding                */
    int              endTime;
    struct thePhase *next;
} phase_t;

#endif /* CONFIG_H */
