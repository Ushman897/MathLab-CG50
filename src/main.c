
#include <gint/display.h>
#include <gint/keyboard.h>

#define BG       C_RGB(7, 18, 35)
#define PANEL    C_RGB(15, 37, 57)
#define CYAN     C_RGB(40, 210, 240)
#define WHITE    C_RGB(245, 248, 252)
#define MUTED    C_RGB(145, 170, 190)
#define BORDER   C_RGB(35, 75, 100)

typedef enum {
    EQUATION,
    DIFFERENTIATE,
    INTEGRATE,
    GRAPH,
    HISTORY,
    SETTINGS
} Module;

static const char *names[] = {
    "Equation Solver",
    "Differentiate",
    "Integrate",
    "Graph",
    "History",
    "Settings"
};

static const char *descriptions[] = {
    "Solve equations",
    "Symbolic derivatives",
    "Indefinite integrals",
    "Plot functions",
    "Previous calculations",
    "Preferences"
};

static void background(void)
{
    dclear(BG);
    drect(0, 0, 383, 34, PANEL);
    dtext(12, 9, CYAN, "MATHLAB");
    dtext(310, 12, MUTED, "CG50");
    drect(0, 35, 383, 36, BORDER);
}

static void button(int x, int y, int number)
{
    drect(x, y, x + 174, y + 32, PANEL);
    drect(x, y, x + 2, y + 32, CYAN);

    char label[] = "F1";
    label[1] = '1' + number;

    dtext(x + 9, y + 5, CYAN, label);
    dtext(x + 34, y + 5, WHITE, names[number]);
    dtext(x + 9, y + 20, MUTED, descriptions[number]);
}

static void footer(void)
{
    drect(0, 190, 383, 191, BORDER);
    dtext(12, 201, CYAN, "F1-F6 SELECT");
    dtext(285, 201, MUTED, "EXIT");
}

static void menu(void)
{
    background();

    dtext(12, 46, WHITE, "MATHEMATICAL SYSTEM");
    dtext(12, 59, MUTED, "Select a module");

    button(12, 75, 0);
    button(198, 75, 1);

    button(12, 113, 2);
    button(198, 113, 3);

    button(12, 151, 4);
    button(198, 151, 5);

    footer();

    dupdate();
}

static void module_screen(Module m)
{
    background();

    dtext(12, 51, CYAN, names[m]);
    drect(12, 76, 371, 77, BORDER);

    dtext(12, 91, WHITE, "MODULE STATUS");
    dtext(12, 112, MUTED, descriptions[m]);

    dtext(12, 143, WHITE,
          "Module ready for development.");

    dtext(12, 165, MUTED,
          "Press EXIT to return.");

    footer();
    dupdate();
}

static int selected_module(int key)
{
    switch(key)
    {
        case KEY_F1: return EQUATION;
        case KEY_F2: return DIFFERENTIATE;
        case KEY_F3: return INTEGRATE;
        case KEY_F4: return GRAPH;
        case KEY_F5: return HISTORY;
        case KEY_F6: return SETTINGS;
        default: return -1;
    }
}

int main(void)
{
    while(1)
    {
        menu();

        key_event_t event = getkey();

        if(event.key == KEY_EXIT)
            break;

        int selected = selected_module(event.key);

        if(selected >= 0)
        {
            module_screen((Module)selected);

            while(1)
            {
                key_event_t e = getkey();

                if(e.key == KEY_EXIT)
                    break;
            }
        }
    }

    return 0;
}
