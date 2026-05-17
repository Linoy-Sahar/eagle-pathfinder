#include "config.h"
#include "list.h"
#include "bmp.h"
#include "flight.h"
#include "thermal.h"
#include "render.h"

/* ════════════════════════════════════════════════════════════════════════
 * Option 1 — Analyze map
 * Reads thermal positions from therm.txt, looks up each thermal's altitude
 * in XC.bmp, and writes the result to therm_res.txt.
 * ════════════════════════════════════════════════════════════════════════ */
static void analyzeMap(void) {
    co_list_t *head = NULL;

    FILE *fpTHERM = fopen(FILE_THERM, "r");
    if (fpTHERM == NULL) {
        printf("Cannot open %s\n", FILE_THERM);
        return;
    }
    convertTHERMtoLIST(fpTHERM, &head);
    fclose(fpTHERM);
    printListTHERM(head);

    if (head == NULL) return;

    FILE *fpXC = fopen(FILE_XC_BMP, "rb");
    if (fpXC == NULL) {
        printf("Cannot open %s\n", FILE_XC_BMP);
        free_co_list(head);
        return;
    }
    int ok = getZ(fpXC, head);
    fclose(fpXC);

    if (ok == -1) {
        free_co_list(head);
        return;
    }

    FILE *fpRES = fopen(FILE_THERM_RES, "w");
    if (fpRES == NULL) {
        printf("Cannot write %s\n", FILE_THERM_RES);
        free_co_list(head);
        return;
    }
    printToTHERM_RES(fpRES, head);
    fclose(fpRES);
    free_co_list(head);
}

/* ════════════════════════════════════════════════════════════════════════
 * Option 2 — Sort thermals by distance from a user-supplied start point
 * ════════════════════════════════════════════════════════════════════════ */
static void sortByDistance(void) {
    int x = 0, y = 0, z = 0;

    FILE *fpXC = fopen(FILE_XC_BMP, "rb");
    if (fpXC == NULL) {
        printf("Cannot open %s\n", FILE_XC_BMP);
    } else {
        int w = fixLittleEndian(fpXC, 18);
        int h = fixLittleEndian(fpXC, 22);
        fclose(fpXC);
        getLegalInput(&x, &y, &z, w, h);
    }

    FILE *fpTR = fopen(FILE_THERM_RES, "r");
    if (fpTR == NULL) {
        printf("Cannot open %s — run option 1 first\n", FILE_THERM_RES);
        return;
    }
    co_list_t *head = createLinkedListforThermRes(fpTR, x, y);
    fclose(fpTR);

    head = bubbleSort(head);
    printListDistances(head);
    free_co_list(head);
}

/* ════════════════════════════════════════════════════════════════════════
 * Main menu
 * ════════════════════════════════════════════════════════════════════════ */
int main(int argc, char **argv) {
    int choice;
    do {
        printf("\n---------------------------------\n");
        printf("       Eagle Flight Simulator\n");
        printf("---------------------------------\n");
        printf("1. Analyze map\n");
        printf("2. Sort thermals by distance\n");
        printf("3. Find fastest path\n");
        printf("4. Numeric temperature simulation\n");
        printf("5. 3-D visualization\n");
        printf("9. Exit\n");
        printf("Enter choice: ");
        scanf("%d", &choice);
        while (getc(stdin) != '\n');
        printf("\n");

        switch (choice) {
        case 1: analyzeMap();             break;
        case 2: sortByDistance();         break;
        case 3: findFastestPath();        break;
        case 4: chapter4();               break;
        case 5: option5(&argc, argv);     break;
        case 9: printf("Bye!\n");         break;
        default: printf("Invalid choice — try again\n"); break;
        }
    } while (choice != 9);

    return 0;
}
