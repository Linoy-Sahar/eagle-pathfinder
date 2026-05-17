#include "list.h"

/* ── Node construction / destruction ─────────────────────────────────── */

co_list_t *convertXYZtoNode(int x, int y, int z) {
    co_list_t *n = malloc(sizeof(co_list_t));
    if (n == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return NULL;
    }
    n->co.x          = x;
    n->co.y          = y;
    n->co.z          = z;
    n->time          = INT_MAX;
    n->distance      = -1;
    n->distance100   = -1;
    n->inShortestPath = 0;
    n->previous      = NULL;
    n->nextTherm     = NULL;
    return n;
}

void free_co_list(co_list_t *head) {
    co_list_t *tmp;
    while (head) {
        tmp  = head->nextTherm;
        free(head);
        head = tmp;
    }
}

/* ── Linked-list utilities ───────────────────────────────────────────── */

co_list_t *findLast(co_list_t *head) {
    if (head == NULL) return NULL;
    while (head->nextTherm != NULL)
        head = head->nextTherm;
    return head;
}

void insertNodeLast(co_list_t **pHead, co_list_t *node) {
    if (*pHead == NULL) {
        *pHead = node;
        return;
    }
    findLast(*pHead)->nextTherm = node;
}

/* ── Phase list ──────────────────────────────────────────────────────── */

phase_t *addItemToPhaseList(phase_t *list, int endTime, int up) {
    phase_t *node = malloc(sizeof(phase_t));
    if (node == NULL) {
        fprintf(stderr, "Memory allocation failed\n");
        return list;
    }
    node->endTime = endTime;
    node->up      = up;
    node->next    = NULL;

    if (list == NULL) return node;

    phase_t *end = list;
    while (end->next != NULL) end = end->next;
    end->next = node;
    return list;
}

void free_phase_list(phase_t *head) {
    phase_t *tmp;
    while (head) {
        tmp  = head;
        head = head->next;
        free(tmp);
    }
}
