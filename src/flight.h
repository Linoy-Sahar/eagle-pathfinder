#ifndef FLIGHT_H
#define FLIGHT_H

#include "config.h"
#include "list.h"

/* ── Thermals list builders ──────────────────────────────────────────── */
void       convertTHERMtoLIST(FILE *fp, co_list_t **pHead);
co_list_t *createLinkedListforThermRes(FILE *fp, int originX, int originY);

/* ── Sorting and display ─────────────────────────────────────────────── */
co_list_t *bubbleSort(co_list_t *head);
void       printListTHERM(co_list_t *head);
void       printListDistances(co_list_t *head);

/* ── Distance helpers ────────────────────────────────────────────────── */
int   calcDist(int x, int y, int thermX, int thermY);
float calcDistFLOAT(int x, int y, int thermX, int thermY);

/* ── User input ──────────────────────────────────────────────────────── */
char *getUnknownLengthInput(void);
void  getLegalInput(int *pX, int *pY, int *pZ, int mapW, int mapH);

/* ── Pathfinding ─────────────────────────────────────────────────────── */
int   findFastestPath(void);  /* returns 0 on success, non-zero otherwise  */

#endif /* FLIGHT_H */
