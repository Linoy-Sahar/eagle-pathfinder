#ifndef LIST_H
#define LIST_H

#include "config.h"

/* ── Basic node construction / destruction ───────────────────────────── */
co_list_t *convertXYZtoNode(int x, int y, int z);
void       free_co_list(co_list_t *head);

/* ── Linked-list utilities ───────────────────────────────────────────── */
co_list_t *findLast(co_list_t *head);
void       insertNodeLast(co_list_t **pHead, co_list_t *node);

/* ── Phase list (temperature simulation) ─────────────────────────────── */
phase_t   *addItemToPhaseList(phase_t *list, int endTime, int up);
void       free_phase_list(phase_t *head);

#endif /* LIST_H */
