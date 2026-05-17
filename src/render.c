#define GL_SILENCE_DEPRECATION
#include <GLUT/glut.h>

#include "render.h"
#include "config.h"

/* ── Coordinate array loaded from data/path.txt ──────────────────────── */

/* Reads path.txt into a flat array of (x, y, z) waypoints. */
static void loadPathCoords(co_t list[10000]) {
    FILE *fp = fopen(FILE_PATH, "r");
    if (fp == NULL) {
        printf("Cannot open %s for 3-D rendering\n", FILE_PATH);
        return;
    }
    char str[1000];
    co_t prev = {0, 0, 0};

    for (int i = 0; fscanf(fp, "%999[^\n]%*c", str) != EOF; i++) {
        if (str[0] == 'c') {
            /* "climb NNN" line — x/y stay the same, z changes */
            list[i].x = prev.x;
            list[i].y = prev.y;
            sscanf(str, "%*6c%d", &list[i].z);
        } else {
            sscanf(str, "%d%*c%d%*c%d", &list[i].x, &list[i].y, &list[i].z);
            prev = list[i];
        }
    }
    fclose(fp);
}

/* ── Colour mapping ──────────────────────────────────────────────────── */

/* Maps altitude (300–2700 m) to a blue→cyan→green→yellow→red gradient. */
static void setAltitudeColor(int z) {
    float t = (float)(z - ALT_MIN) / (float)(ALT_MAX - ALT_MIN);
    if (t < 0.0f) t = 0.0f;
    if (t > 1.0f) t = 1.0f;

    if      (t < 0.25f) glColor3f(0.0f,              t * 4.0f,              1.0f);
    else if (t < 0.50f) glColor3f(0.0f,              1.0f, 1.0f - (t - 0.25f) * 4.0f);
    else if (t < 0.75f) glColor3f((t - 0.50f) * 4.0f, 1.0f,              0.0f);
    else                glColor3f(1.0f, 1.0f - (t - 0.75f) * 4.0f,        0.0f);
}

/* ── Drawing helpers ─────────────────────────────────────────────────── */

static void drawGrid(void) {
    /* X-axis arrow */
    glBegin(GL_LINES);
    glColor3f(0, 1, 1);
    glVertex3f(-1.0f, -1.2f, 0); glVertex3f( 0.0f, -1.2f, 0);
    glVertex3f( 0.0f, -1.2f, 0); glVertex3f(-0.1f, -1.1f, 0);
    glVertex3f( 0.0f, -1.2f, 0); glVertex3f(-0.1f, -1.3f, 0);
    glEnd();
    /* Y-axis arrow */
    glBegin(GL_LINES);
    glColor3f(0, 1, 1);
    glVertex3f(-1.2f, -1.0f, 0); glVertex3f(-1.2f,  0.0f, 0);
    glVertex3f(-1.2f,  0.0f, 0); glVertex3f(-1.3f, -0.1f, 0);
    glVertex3f(-1.2f,  0.0f, 0); glVertex3f(-1.1f, -0.1f, 0);
    glEnd();
    /* Grid lines */
    glColor3f(1, 1, 1);
    for (int i = 0; i < 21; i++) {
        float p = i / 10.0f - 1.0f;
        glBegin(GL_LINES);
        glVertex3f(p, -1, 0); glVertex3f(p,  1, 0);
        glEnd();
        glBegin(GL_LINES);
        glVertex3f(-1, p, 0); glVertex3f( 1, p, 0);
        glEnd();
    }
}

static void drawDot(co_t co) {
    glPushMatrix();
    setAltitudeColor(co.z);
    glTranslatef(co.x / 40000.0f - 1.0f,
                 co.y / 40000.0f - 1.0f,
                 co.z /  6000.0f);
    glutSolidSphere(0.012f, 8, 8);
    glPopMatrix();
}

/* ── GLUT callbacks ──────────────────────────────────────────────────── */

static void renderScene(int key) {
    static co_t  coords[10000]  = {{0}};
    static int   loaded         = 0;
    static int   rotation       = 0;

    if (!loaded) { loadPathCoords(coords); loaded = 1; }

    if (key == GLUT_KEY_RIGHT) rotation++;
    if (key == GLUT_KEY_LEFT)  rotation--;

    glEnable(GL_DEPTH_TEST);
    glClearColor(0.05f, 0.05f, 0.1f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    gluPerspective(35, 1.0f, 0.1f, 100);

    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
    glTranslatef(0.0f, -0.3f, -5.0f);
    glRotatef(-90.0f, 1, 0, 0);
    glRotatef(10.0f + (float)rotation, 0, 0, 1);

    glColor3f(0, 1, 1);
    drawGrid();

    /* Flight path as a colour-coded line strip */
    glLineWidth(2.0f);
    glBegin(GL_LINE_STRIP);
    for (int i = 0; coords[i].x != 0 || coords[i].y != 0 || coords[i].z != 0; i++) {
        setAltitudeColor(coords[i].z);
        glVertex3f(coords[i].x / 40000.0f - 1.0f,
                   coords[i].y / 40000.0f - 1.0f,
                   coords[i].z /  6000.0f);
    }
    glEnd();
    glLineWidth(1.0f);

    /* Waypoint spheres */
    for (int i = 0; coords[i].x != 0 || coords[i].y != 0 || coords[i].z != 0; i++)
        drawDot(coords[i]);

    glutSwapBuffers();
    glutPostRedisplay();
}

static void onDisplay(void)             { renderScene(0); }
static void onSpecial(int k, int x, int y) { (void)x; (void)y; renderScene(k); }

/* ── Public entry point ──────────────────────────────────────────────── */

void option5(int *argc, char **argv) {
    FILE *f = fopen(FILE_PATH, "r");
    if (f == NULL) {
        printf("No path data found — run option 3 first to generate %s\n", FILE_PATH);
        return;
    }
    fclose(f);

    glutInit(argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGB | GLUT_DEPTH);
    glutInitWindowSize(800, 800);
    glutCreateWindow("Eagle Flight Path  —  arrow keys to rotate");
    glutDisplayFunc(onDisplay);
    glutSpecialFunc(onSpecial);
    glutMainLoop();
}
