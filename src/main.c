
#include <gint/display.h>
#include <gint/keyboard.h>

#include <math.h>
#include <stdio.h>
#include <string.h>

#include "parser.h"

#define BG       C_RGB(7, 18, 35)
#define PANEL    C_RGB(15, 37, 57)
#define CYAN     C_RGB(40, 210, 240)
#define WHITE    C_RGB(245, 248, 252)
#define MUTED    C_RGB(145, 170, 190)
#define BORDER   C_RGB(35, 75, 100)

#define INPUT_SIZE 64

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

static Parser parser;
static char input[INPUT_SIZE];
static char result_text[64];
static int show_result = 0;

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
    dtext(12, 143, WHITE, "Module under development.");
    dtext(12, 165, MUTED, "Press EXIT to return.");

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

static void append(const char *text)
{
    size_t used = strlen(input);
    size_t available = INPUT_SIZE - used - 1;

    if(available == 0)
        return;

    strncat(input, text, available);
    show_result = 0;
}

static void remove_last(void)
{
    size_t length = strlen(input);

    if(length > 0)
        input[length - 1] = '\0';

    show_result = 0;
}

static void calculate(void)
{
    int root = parser_parse(&parser, input);

    if(root < 0)
    {
        strcpy(result_text, "Invalid expression.");
        show_result = 1;
        return;
    }

    double answer;

    ParserStatus status = parser_evaluate(
        &parser, root, 2.0, &answer
    );

    if(status == PARSER_OK)
    {
        snprintf(
            result_text,
            sizeof(result_text),
            "Result: %.10g",
            answer
        );
    }
    else if(status == PARSER_DIV_ZERO)
    {
        strcpy(result_text, "Division by zero.");
    }
    else if(status == PARSER_DOMAIN)
    {
        strcpy(result_text, "Outside valid domain.");
    }
    else
    {
        strcpy(result_text, "Evaluation failed.");
    }

    show_result = 1;
}

static void draw_expression(void)
{
    background();

    dtext(12, 49, CYAN, "EXPRESSION EVALUATOR");
    dtext(12, 67, MUTED, "Enter a mathematical expression:");

    drect(12, 86, 371, 114, PANEL);
    dtext(18, 96, WHITE, input[0] ? input : "Enter expression...");

    dtext(12, 127, MUTED, "Evaluation value: x = 2");

    if(show_result)
        dtext(12, 148, CYAN, result_text);

    dtext(12, 169, MUTED,
          "SIN COS TAN LN LOG X ^ ( )");

    footer();
    dupdate();
}

static void expression_screen(void)
{
    input[0] = '\0';
    result_text[0] = '\0';
    show_result = 0;

    while(1)
    {
        draw_expression();

        key_event_t event = getkey();
        int key = event.key;

        if(key == KEY_EXIT)
            return;

        if(key == KEY_EXE)
        {
            if(input[0])
                calculate();

            continue;
        }

        if(key == KEY_DEL)
        {
            remove_last();
            continue;
        }

        if(key == KEY_ACON)
        {
            input[0] = '\0';
            show_result = 0;
            continue;
        }

        switch(key)
        {
            case KEY_0: append("0"); break;
            case KEY_1: append("1"); break;
            case KEY_2: append("2"); break;
            case KEY_3: append("3"); break;
            case KEY_4: append("4"); break;
            case KEY_5: append("5"); break;
            case KEY_6: append("6"); break;
            case KEY_7: append("7"); break;
            case KEY_8: append("8"); break;
            case KEY_9: append("9"); break;

            case KEY_XOT: append("x"); break;

            case KEY_ADD: append("+"); break;
            case KEY_SUB: append("-"); break;
            case KEY_NEG: append("-"); break;
            case KEY_MUL: append("*"); break;
            case KEY_DIV: append("/"); break;
            case KEY_POWER: append("^"); break;

            case KEY_DOT: append("."); break;
            case KEY_LEFTP: append("("); break;
            case KEY_RIGHTP: append(")"); break;

            case KEY_SIN: append("sin("); break;
            case KEY_COS: append("cos("); break;
            case KEY_TAN: append("tan("); break;
            case KEY_LN: append("ln("); break;
            case KEY_LOG: append("log("); break;

            default: break;
        }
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

        if(selected == EQUATION)
        {
            expression_screen();
        }
        else if(selected >= 0)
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
