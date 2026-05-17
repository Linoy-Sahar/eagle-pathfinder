#include "flight.h"
#include "bmp.h"

/* ════════════════════════════════════════════════════════════════════════
 * Thermals list builders
 * ════════════════════════════════════════════════════════════════════════ */

void convertTHERMtoLIST(FILE *fp, co_list_t **pHead) {
    int x, y;
    while (fscanf(fp, "%d%*c%d%*c", &x, &y) == 2) {
        co_list_t *node = convertXYZtoNode(x, y, 0);
        if (node == NULL) return;
        node->distance = 0;
        node->time     = 0;
        insertNodeLast(pHead, node);
    }
}

co_list_t *createLinkedListforThermRes(FILE *fp, int originX, int originY) {
    int x, y, z;
    co_list_t *head = NULL, *last = NULL;

    while (fscanf(fp, "%d%*c%d%*c%d%*c", &x, &y, &z) == 3) {
        co_list_t *node = convertXYZtoNode(x, y, z);
        if (node == NULL) return head;
        node->distance = calcDist(originX, originY, x, y);

        if (head == NULL) {
            head = last = node;
        } else {
            last->nextTherm  = node;
            node->previous   = last;
            last             = node;
        }
    }
    return head;
}

/* ════════════════════════════════════════════════════════════════════════
 * Sorting and display
 * ════════════════════════════════════════════════════════════════════════ */

/* In-place bubble sort on the distance field (ascending). */
co_list_t *bubbleSort(co_list_t *head) {
    if (head == NULL || head->nextTherm == NULL) return head;

    int swapped;
    do {
        swapped = 0;
        co_list_t *a = head, *b = head->nextTherm;
        while (b != NULL) {
            if (b->distance < a->distance) {
                /* Unlink b and re-insert before a */
                if (a->previous == NULL) {
                    a->nextTherm = b->nextTherm;
                    if (b->nextTherm) b->nextTherm->previous = a;
                    b->previous  = NULL;
                    b->nextTherm = a;
                    a->previous  = b;
                    head = b;
                } else {
                    a->nextTherm = b->nextTherm;
                    if (b->nextTherm) b->nextTherm->previous = a;
                    b->previous         = a->previous;
                    b->nextTherm        = a;
                    a->previous->nextTherm = b;
                    a->previous         = b;
                }
                swapped = 1;
            }
            a = b;
            b = a->nextTherm;
        }
    } while (swapped);

    return head;
}

void printListTHERM(co_list_t *head) {
    if (head == NULL) { printf("Empty thermals list\n"); return; }
    printf("Thermals\n   x         y\n======  ======\n");
    while (head != NULL) {
        printf("%6d  %6d\n", head->co.x, head->co.y);
        head = head->nextTherm;
    }
}

void printListDistances(co_list_t *head) {
    printf("       x         y   Distance to start\n");
    printf("-------- --------- -----------------\n");
    while (head != NULL) {
        printf("%8d,%8d,%8d\n", head->co.x, head->co.y, head->distance);
        head = head->nextTherm;
    }
}

/* ════════════════════════════════════════════════════════════════════════
 * Distance helpers
 * ════════════════════════════════════════════════════════════════════════ */

int calcDist(int x, int y, int tx, int ty) {
    float dx = (float)(x - tx);
    float dy = (float)(y - ty);
    return (int)roundf(sqrtf(dx * dx + dy * dy));
}

float calcDistFLOAT(int x, int y, int tx, int ty) {
    float dx = (float)(x - tx);
    float dy = (float)(y - ty);
    return sqrtf(dx * dx + dy * dy);
}

/* ════════════════════════════════════════════════════════════════════════
 * User input validation
 * ════════════════════════════════════════════════════════════════════════ */

/* Reads a line of arbitrary length from stdin; caller must free the result. */
char *getUnknownLengthInput(void) {
    size_t cap = 64, len = 0;
    char  *buf = malloc(cap);
    if (buf == NULL) return NULL;

    int c;
    while ((c = getc(stdin)) != EOF && c != '\n') {
        if (len + 2 > cap) {
            cap *= 2;
            char *tmp = realloc(buf, cap);
            if (tmp == NULL) { free(buf); return NULL; }
            buf = tmp;
        }
        buf[len++] = (char)c;
    }
    buf[len] = '\0';
    return buf;
}

static int isDigitChar(char c) { return c >= '0' && c <= '9'; }
static int isWS(char c)        { return c == ' ' || c == '\t'; }

static int commaCount(const char *s) {
    int n = 0;
    while (*s) { if (*s++ == ',') n++; }
    return n;
}

/* Returns 1 if every adjacent character pair in the coordinate string is valid. */
static int validFormat(const char *str) {
    int len = (int)strlen(str);
    for (int i = 0; i < len - 1; i++) {
        char a = str[i], b = str[i + 1];
        int ok = (isWS(a))                                ||
                 (isDigitChar(a) && (isDigitChar(b) || b == ',' || b == '\0')) ||
                 (a == ','       && (isWS(b) || isDigitChar(b)));
        if (!ok) return 0;
    }
    return 1;
}

static int inRange(int v, int lo, int hi, const char *label) {
    if (v < lo || v > hi) {
        printf("  %s out of range — must be between %d and %d\n", label, lo, hi);
        return 0;
    }
    return 1;
}

static int parseAndValidate(const char *str, int *px, int *py, int *pz,
                             int mapW, int mapH) {
    if (sscanf(str, "%d%*c%d%*c%d", px, py, pz) != 3) return 0;
    int maxX = mapW * 100 - 300;
    int maxY = mapH * 100 - 300;
    return inRange(*px, 300, maxX,          "x")
        && inRange(*py, 300, maxY,          "y")
        && inRange(*pz, START_ALT_MIN, START_ALT_MAX, "z (altitude)");
}

void getLegalInput(int *pX, int *pY, int *pZ, int mapW, int mapH) {
    printf("\n--- Start Coordinates ---\n");
    printf("  x : 300 to %d  (metres, east-west)\n",  mapW * 100 - 300);
    printf("  y : 300 to %d  (metres, north-south)\n", mapH * 100 - 300);
    printf("  z : %d to %d  (metres above sea level, eagle start altitude)\n",
           START_ALT_MIN, START_ALT_MAX);
    printf("Format: x,y,z   e.g.  5000,5000,800\n\n");

    for (;;) {
        printf("Enter start coordinates (x,y,z): ");
        char *str = getUnknownLengthInput();
        if (str == NULL) continue;

        if (commaCount(str) != 2 || !validFormat(str)) {
            printf("Invalid format — use three comma-separated integers, e.g. 5000,5000,800\n");
            free(str);
            continue;
        }

        if (!parseAndValidate(str, pX, pY, pZ, mapW, mapH)) {
            free(str);
            continue;
        }

        free(str);
        return;
    }
}

/* ════════════════════════════════════════════════════════════════════════
 * Pathfinding (Bellman-Ford)
 * ════════════════════════════════════════════════════════════════════════ */

/* Maximum glide radius from altitude z (metres horizontal). */
static int calcRadius(int z) {
    return (z - GROUND) * (int)GLIDE_RATIO;
}

/* Time (seconds) to glide from curr to runner and climb to runner's altitude. */
static int calcTimeToThermTop(co_list_t *curr, co_list_t *runner) {
    float dist     = calcDistFLOAT(curr->co.x, curr->co.y, runner->co.x, runner->co.y);
    float glideAlt = curr->co.z - dist / GLIDE_RATIO;
    float climbNeeded = (float)(runner->co.z) - glideAlt;
    return (int)roundf(dist / EAGLE_SPEED + climbNeeded / THERMAL_CLIMB);
}

/* Prepares all nodes for Bellman-Ford and links start→thermals→target. */
static co_list_t *buildGraph(co_list_t *start, co_list_t *thermals,
                              co_list_t *target) {
    /* Attach thermals and target to start */
    start->nextTherm   = thermals;
    target->previous   = NULL;

    /* Walk to last thermal and attach target */
    co_list_t *tail = start;
    while (tail->nextTherm != NULL) tail = tail->nextTherm;
    tail->nextTherm    = target;

    /* Initialise all nodes */
    co_list_t *n = start;
    while (n != NULL) {
        if (n->nextTherm) n->nextTherm->previous = n;
        n->distance      = calcRadius(n->co.z);
        n->distance100   = (n->co.z - GROUND - T_BASE) * (int)GLIDE_RATIO;
        n->time          = INT_MAX;
        n->inShortestPath = 0;
        n = n->nextTherm;
    }
    start->time = 0;
    return start;
}

/* Iterative Bellman-Ford: relax all edges until no improvement. */
static void relaxEdges(co_list_t *head, co_list_t *target) {
    int changed;
    do {
        changed = 0;
        for (co_list_t *curr = head; curr != NULL; curr = curr->nextTherm) {
            if (curr->time == INT_MAX || curr == target) continue;

            /* Can curr glide directly to the target? */
            int dTarget = calcDist(curr->co.x, curr->co.y,
                                   target->co.x, target->co.y);
            if (dTarget < curr->distance) {
                int t = (int)floor(dTarget / (double)EAGLE_SPEED);
                if (target->time > curr->time + t) {
                    target->time     = curr->time + t;
                    target->previous = curr;
                    changed = 1;
                }
            }

            /* Try reaching every thermal from curr */
            for (co_list_t *nb = head; nb != NULL; nb = nb->nextTherm) {
                if (nb == curr || nb == target) continue;
                int d = calcDist(curr->co.x, curr->co.y, nb->co.x, nb->co.y);
                if (d < curr->distance100) {
                    int t = calcTimeToThermTop(curr, nb);
                    if (nb->time > curr->time + t) {
                        nb->time     = curr->time + t;
                        nb->previous = curr;
                        changed = 1;
                    }
                }
            }
        }
    } while (changed);
}

static void markShortestPath(co_list_t *node, co_list_t *start) {
    while (node != start) {
        node->inShortestPath = 1;
        node = node->previous;
    }
    start->inShortestPath = 1;
}

static void removeOffPathNodes(co_list_t *start) {
    co_list_t *n = start, *tmp;
    while (n->nextTherm != NULL) {
        if (n->nextTherm->inShortestPath) {
            n = n->nextTherm;
        } else {
            tmp = n->nextTherm;
            n->nextTherm = tmp->nextTherm;
            free(tmp);
        }
    }
}

/* Relinks nextTherm pointers to follow the previous chain in forward order. */
static void relinkForward(co_list_t *last) {
    while (last->previous != NULL) {
        last->previous->nextTherm = last;
        last = last->previous;
    }
}

static void showPath(co_list_t *path) {
    if (path->nextTherm == NULL) {
        printf("(%d,%d) end\n", path->co.x, path->co.y);
        return;
    }
    printf("(%d,%d) --> ", path->co.x, path->co.y);
    showPath(path->nextTherm);
}

/* ── Path file writer ─────────────────────────────────────────────────── */

/* Sets the destination node's z to the altitude the eagle arrives at. */
static void setDestAltitude(co_list_t *path) {
    while (path->nextTherm) path = path->nextTherm;
    if (path->previous == NULL) return;
    float dist    = calcDistFLOAT(path->previous->co.x, path->previous->co.y,
                                  path->co.x, path->co.y);
    path->co.z = (int)((float)path->previous->co.z - dist / GLIDE_RATIO);
}

/* Writes step-by-step waypoints (including thermic climbs) to fpPATH.
   Takes ownership of path and fpPATH — both are freed/closed on return. */
static void writePathFile(FILE *fpPATH, co_list_t *path) {
    setDestAltitude(path);

    co_list_t *cur = path;
    while (cur != NULL) {
        fprintf(fpPATH, "%d,%d,%d - time %d\n",
                cur->co.x, cur->co.y, cur->co.z, cur->time);

        if (cur->nextTherm != NULL) {
            /* Glide segment waypoints every 360 m */
            int   x0 = cur->co.x, y0 = cur->co.y;
            int   x1 = cur->nextTherm->co.x, y1 = cur->nextTherm->co.y;
            int   h  = cur->co.z;
            float D  = calcDistFLOAT(x0, y0, x1, y1);
            for (float d = 360.0f; d < D; d += 360.0f) {
                int x = (int)(x0 + d / D * (x1 - x0));
                int y = (int)(y0 + d / D * (y1 - y0));
                h -= (int)GLIDE_RATIO;   /* 1 m descent per glide-ratio metres */
                fprintf(fpPATH, "%d,%d,%d\n", x, y, h);
            }
        }

        /* Thermal climb segment (not for the final destination) */
        if (cur->nextTherm != NULL && cur->nextTherm->nextTherm != NULL) {
            float D        = calcDistFLOAT(cur->co.x, cur->co.y,
                                           cur->nextTherm->co.x, cur->nextTherm->co.y);
            int   lowestZ  = (int)(cur->co.z - D / GLIDE_RATIO);
            int   arrTime  = cur->time + (int)(D / EAGLE_SPEED);
            fprintf(fpPATH, "%d,%d,%d - time %d\n",
                    cur->nextTherm->co.x, cur->nextTherm->co.y, lowestZ, arrTime);
            for (int alt = lowestZ + 50; alt < cur->nextTherm->co.z; alt += 50)
                fprintf(fpPATH, "climb %d\n", alt);
        }

        cur = cur->nextTherm;
    }
    fclose(fpPATH);
    free_co_list(path);
}

/* ── Top-level pathfinding entry ──────────────────────────────────────── */

static co_list_t *promptDestination(void) {
    printf("\n--- Destination Coordinates ---\n");
    printf("  x : 300 to 72300  (metres)\n");
    printf("  y : 300 to 76300  (metres)\n");
    printf("  The destination must be reachable by gliding from a nearby thermal.\n");
    printf("  Example: 40000,40000\n\n");
    printf("Enter destination (x,y): ");

    int x, y;
    scanf("%d%*c%d", &x, &y);
    return convertXYZtoNode(x, y, -1);
}

/* Returns 0 if a path was found, non-zero otherwise. */
static int runPathfinder(co_list_t *start, co_list_t *thermals) {
    co_list_t *target = promptDestination();
    if (target == NULL) return -1;

    co_list_t *graph = buildGraph(start, thermals, target);
    relaxEdges(graph, target);

    if (target->time < INT_MAX) {
        markShortestPath(target, graph);
        removeOffPathNodes(graph);
        relinkForward(target);
        showPath(graph);
        printf("Total time: %d seconds\n", target->time);
        return 0;
    }

    printf("Destination (%d,%d) is unreachable.\n", target->co.x, target->co.y);
    printf("  No thermal is close enough to glide from to that point.\n");
    printf("  Try a destination within ~15000 m of a known thermal.\n");
    return 1;
}

int findFastestPath(void) {
    int x = 0, y = 0, z = 0;

    FILE *fpXC = fopen(FILE_XC_BMP, "rb");
    if (fpXC == NULL) {
        printf("Cannot open %s\n", FILE_XC_BMP);
        return -1;
    }
    int imageW = fixLittleEndian(fpXC, 18);
    int imageH = fixLittleEndian(fpXC, 22);

    getLegalInput(&x, &y, &z, imageW, imageH);
    co_list_t *start = convertXYZtoNode(x, y, z);

    co_list_t *thermals = NULL;
    FILE *fpTR = fopen(FILE_THERM_RES, "r");
    if (fpTR == NULL) {
        printf("Cannot open %s — run option 1 first\n", FILE_THERM_RES);
    } else {
        thermals = createLinkedListforThermRes(fpTR, x, y);
        fclose(fpTR);
    }

    int pathFound = runPathfinder(start, thermals);

    /* Determine what to draw on the result BMP */
    co_list_t *drawPath;
    if (pathFound != 0) {
        /* No route found — just show the start position */
        co_list_t *tail = start;
        while (tail->nextTherm != NULL) tail = tail->nextTherm;
        drawPath = convertXYZtoNode(tail->co.x, tail->co.y, tail->co.z);
        free_co_list(start);
    } else {
        drawPath = start;
    }

    FILE *fpRES = fopen(FILE_RESULT_BMP, "wb");
    if (fpRES == NULL) {
        fclose(fpXC);
        free_co_list(drawPath);
        return -1;
    }
    copyBMP(fpRES, fpXC);   /* closes fpXC */
    paintPath(fpRES, drawPath, pathFound, imageW, imageH);  /* closes fpRES */

    if (pathFound != 0) {
        free_co_list(drawPath);
        return pathFound;
    }

    FILE *fpPATH = fopen(FILE_PATH, "w");
    if (fpPATH == NULL) {
        free_co_list(drawPath);
        return -1;
    }
    writePathFile(fpPATH, drawPath);  /* closes fpPATH, frees drawPath */
    return 0;
}
