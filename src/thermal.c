#include "thermal.h"
#include "config.h"
#include "list.h"

/* ── path.txt parser ─────────────────────────────────────────────────── */

static int hasDash(const char *str) {
    while (*str) {
        if (*str == '-') return 1;
        str++;
    }
    return 0;
}

/* Reads data/path.txt and builds a phase list (alternating climb/glide). */
static phase_t *buildPhaseList(int *ok) {
    FILE *fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        printf("Cannot read %s\n", FILE_PATH);
        *ok = 0;
        return NULL;
    }
    *ok = 1;

    char line[1000];
    /* Skip the first line (start-node header). */
    fscanf(fp, "%*[^\n]"); fgetc(fp);

    phase_t *list = NULL;
    int up = 0;

    while (fscanf(fp, "%999[^\n]", line) != EOF) {
        fgetc(fp);  /* consume newline */
        if (hasDash(line)) {
            int t;
            sscanf(line, "%*[^-]%*[^0-9]%d", &t);
            list = addItemToPhaseList(list, t, up);
            up = (up == 1) ? 0 : 1;
        }
        memset(line, 0, sizeof(line));
    }
    fclose(fp);
    return list;
}

/* ── User prompts ────────────────────────────────────────────────────── */

static int promptMaxTemp(void) {
    int v, res;
    printf("Please enter the maximum allowed temperature (integer):\n");
    res = scanf("%d", &v);
    while (getc(stdin) != '\n');
    while (res != 1 || v < 0) {
        printf("Bad input, try again\n");
        res = scanf("%d", &v);
        while (getc(stdin) != '\n');
    }
    return v;
}

static int promptTimeInterval(void) {
    int v, res;
    printf("Please enter an integer time interval in seconds for temperature display:\n");
    res = scanf("%d", &v);
    while (getc(stdin) != '\n');
    while (res != 1 || v <= 0) {
        printf(v <= 0 ? "Time interval must be greater than 0. Re-enter:\n"
                      : "Bad input, try again\n");
        res = scanf("%d", &v);
        while (getc(stdin) != '\n');
    }
    return v;
}

static double maxPhaseTime(phase_t *head) {
    while (head->next != NULL) head = head->next;
    return (double)head->endTime;
}

/* ── chapter4 ─────────────────────────────────────────────────────────── */

/*
 * Simulates eagle body temperature using the first-order ODE:
 *   dT/dt = h_io * A * (T_io - T) / C   plus a metabolic heat term Q
 * Discretised with a fixed step delta = 0.01 s.
 *
 * Climbing phase:  convection coefficient h_in, ambient temp T_in
 * Gliding phase:   convection coefficient h_out, ambient temp T_out
 */
void chapter4(void) {
    int ok;
    phase_t *phases = buildPhaseList(&ok);
    if (!ok) return;

    int maxTemp      = promptMaxTemp();
    int timeInterval = promptTimeInterval();

    if (phases == NULL) {
        printf("Time       Temperature\n========== ==========\n         0   25.00000\n");
        return;
    }

    /* Thermal model parameters */
    const double C     = 1.3;   /* heat capacity                */
    const double A     = 0.1;   /* surface area coefficient     */
    const double Q     = 0.5;   /* metabolic heat generation    */
    const double h_in  = 0.1;   /* convection coeff — climbing  */
    const double T_in  = 30.0;  /* ambient temp — climbing (°C) */
    const double h_out = 5.0;   /* convection coeff — gliding   */
    const double T_out = 10.0;  /* ambient temp — gliding (°C)  */
    const double delta = 0.01;  /* time step (s)                */

    double currTemp = 25.0;
    double currTime = 0.0;
    double maxTime  = maxPhaseTime(phases);
    double h_io     = h_out;
    double T_io     = T_out;
    int    nextPrint = timeInterval;

    phase_t *ph = phases;

    printf("Time       Temperature\n========== ==========\n         0   25.00000\n");

    while (currTime < maxTime) {
        if (currTime > ph->endTime && ph->next != NULL) {
            ph  = ph->next;
            h_io = ph->up ? h_in  : h_out;
            T_io = ph->up ? T_in  : T_out;
        }
        /* Implicit Euler step */
        currTemp = (C * currTemp / delta + h_io * A * T_io + Q)
                 / (C / delta + h_io * A);

        if (currTemp > maxTemp) {
            printf("ALERT! OVERHEATING AT TIME: %.2f s\n", currTime);
            free_phase_list(phases);
            return;
        }
        if (currTime >= nextPrint) {
            printf("%10d %10.5f\n", nextPrint, currTemp);
            nextPrint += timeInterval;
        }
        currTime += delta;
    }
    free_phase_list(phases);
}
