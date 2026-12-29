
#include <gint/display.h>
#include <gint/keyboard.h>

#define BG       C_RGB(7, 18, 35)
#define PANEL    C_RGB(15, 37, 57)
#define CYAN     C_RGB(40, 210, 240)
#define WHITE    C_RGB(245, 248, 252)
#define MUTED    C_RGB(145, 170, 190)
#define BORDER   C_RGB(35, 75, 100)

typedef enum {
    MODULE_EQUATION,
    MODULE_DIFFERENTIATE,
    MODULE_INTEGRATE,
    MODULE_GRAPH,
    MODULE_HISTORY,
    MODULE_SETTINGS
} Module;

static const char *module_names[] = {
    "Equation Solver",
    "Differentiate",
    "Integrate",
    "Graph",
    "History",
    "Settings"
};

static const char *module_descriptions[] = {
    "Solve linear, quadratic and polynomial equations.",
    "Calculate symbolic derivatives.",
    "Calculate indefinite and symbolic integrals.",
    "Plot and analyse mathematical functions.",
    "View previous calculations.",
    "Configure MathLab preferences."
};

static void draw_background(void)
{
    dclear(BG);

    drect(0, 0, 383, 34, PANEL);

    dtext(12, 9, CYAN, "MATHLAB");
    dtext(310, 12, MUTED, "CG50");

    drect(0, 35, 383, 36, BORDER);
}

static void draw_button(int x, int y, int key,
                        const char *name,
                        const char *description)
{
    drect(x, y, x + 174, y + 43, PANEL);
    drect(x, y, x + 2, y + 43, CYAN);

    char key_label[] = "F1";
    key_label[1] = '1' + key;

    dtext(x + 10, y + 7, CYAN, key_label);
    dtext(x + 35, y + 7, WHITE, name);
    dtext(x + 10, y + 25, MUTED, description);
}

static void draw_footer(void)
{
    drect(0, 193, 383, 194, BORDER);

    dtext(12, 201, CYAN, "F1-F6 SELECT");
    dtext(285, 201, MUTED, "EXIT");
}

static void draw_menu(void)
{
    draw_background();

    dtext(12, 46, WHITE, "MATHEMATICAL SYSTEM");
    dtext(12, 61, MUTED, "Select a module");

    draw_button(12, 82, 0,
                "Equation Solver", "Solve equations");

    draw_button(198, 82, 1,
                "Differentiate", "Symbolic derivatives");

    draw_button(12, 134, 2,
                "Integrate", "Indefinite integrals");

    draw_button(198, 134, 3,
                "Graph", "Plot functions");

    draw_footer();

    dupdate();
}

static void draw_module(Module module)
{
    draw_background();

    dtext(12, 51, CYAN, module_names[module]);

    drect(12, 76, 371, 77, BORDER);

    dtext(12, 91, WHITE, "MODULE STATUS");

    dtext(12, 112, MUTED,
          module_descriptions[module]);

    dtext(12, 143, WHITE,
          "This module is being developed.");

    dtext(12, 165, MUTED,
          "Press EXIT to return to the main menu.");

    dupdate();
}

static int handle_menu_key(int key)
{
    switch(key)
    {
        case KEY_F1: return MODULE_EQUATION;
        case KEY_F2: return MODULE_DIFFERENTIATE;
        case KEY_F3: return MODULE_INTEGRATE;
        case KEY_F4: return MODULE_GRAPH;
        case KEY_F5: return MODULE_HISTORY;
        case KEY_F6: return MODULE_SETTINGS;
        default: return -1;
    }
}

int main(void)
{
    int running = 1;

    while(running)
    {
        draw_menu();

        key_event_t event = getkey();

        if(event.key == KEY_EXIT)
        {
            running = 0;
            continue;
        }

        int selected = handle_menu_key(event.key);

        if(selected >= 0)
        {
            draw_module((Module)selected);

            while(1)
            {
                key_event_t module_event = getkey();

                if(module_event.key == KEY_EXIT)
                    break;
            }
        }
    }

    return 0;
}
