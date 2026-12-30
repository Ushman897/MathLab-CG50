
#include <gint/display.h>
#include <gint/keyboard.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"

#define BG       C_RGB(0, 0, 0)
#define PANEL    C_RGB(18, 18, 18)
#define CYAN     C_RGB(40, 210, 240)
#define WHITE    C_RGB(255, 255, 255)
#define MUTED    C_RGB(175, 175, 175)
#define BORDER   C_RGB(65, 65, 65)

#define INPUT_SIZE 64
#define RESULT_SIZE 128

#define WORKING_VISIBLE 3
#define WORKING_Y 101
#define WORKING_SPACING 25

typedef enum {
    EQUATION, DIFFERENTIATE, INTEGRATE,
    GRAPH, HISTORY, SETTINGS
} Module;

static const char *names[] = {
    "Equation Solver", "Differentiate", "Integrate",
    "Graph", "History", "Settings"
};

static const char *descriptions[] = {
    "Solve equations", "Symbolic derivatives",
    "Definite and indefinite integrals", "Plot functions",
    "Previous calculations", "Preferences"
};
