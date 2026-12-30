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

static Parser parser;
static IntegralWorking integral_working;

static char input[INPUT_SIZE];
static char result_text[RESULT_SIZE];
static int show_result;

/* --------------------------------------------------
   MATHEMATICAL SYMBOLS AND TEXT RENDERING
   -------------------------------------------------- */

static void draw_integral_symbol(int x, int y)
{
    dline(x + 9, y - 4, x + 6, y - 4, WHITE);
    dline(x + 6, y - 4, x + 5, y - 2, WHITE);
    dline(x + 5, y - 2, x + 4, y + 3, WHITE);
    dline(x + 4, y + 3, x + 3, y + 10, WHITE);
    dline(x + 3, y + 10, x + 1, y + 14, WHITE);
    dline(x + 1, y + 14, x - 1, y + 15, WHITE);
}

static int superscript_character(
    const unsigned char *s,
    char *digit
)
{
    if(s[0] == 0xC2)
    {
        if(s[1] == 0xB2) { *digit = '2'; return 2; }
        if(s[1] == 0xB3) { *digit = '3'; return 2; }
        if(s[1] == 0xB9) { *digit = '1'; return 2; }
    }

    if(s[0] == 0xE2 && s[1] == 0x81)
    {
        if(s[2] >= 0xB0 && s[2] <= 0xB9)
        {
            *digit = '0' + (s[2] - 0xB0);
            return 3;
        }

        if(s[2] == 0xBB)
        {
            *digit = '-';
            return 3;
        }
    }

    return 0;
}

/* Returns the number of visible characters, not UTF-8 bytes. */
static int math_text_width(const char *text)
{
    int width = 0;

    for(int i = 0; text[i];)
    {
        char digit;

        int bytes = superscript_character(
            (const unsigned char *)&text[i],
            &digit
        );

        if(bytes)
        {
            width += 7;
            i += bytes;
        }
        else if((unsigned char)text[i] >= 0xF0)
        {
            width += 7;
            i += 4;
        }
        else if((unsigned char)text[i] >= 0xE0)
        {
            width += 7;
            i += 3;
        }
        else if((unsigned char)text[i] >= 0xC0)
        {
            width += 7;
            i += 2;
        }
        else
        {
            width += 7;
            i++;
        }
    }

    return width;
}

static void draw_math_text(
    int x,
    int y,
    int color,
    const char *text
)
{
    int cursor = x;

    for(int i = 0; text[i];)
    {
        char digit;

        int bytes = superscript_character(
            (const unsigned char *)&text[i],
            &digit
        );

        if(bytes)
        {
            char temporary[2] = { digit, '\0' };

            dtext(cursor, y - 5, color, temporary);

            cursor += 7;
            i += bytes;
            continue;
        }

        /*
           ASCII characters are drawn individually.
           UTF-8 characters are passed to dtext as
           complete sequences rather than separate bytes.
        */

        unsigned char c = (unsigned char)text[i];

        if(c < 0x80)
        {
            char temporary[2] = { text[i], '\0' };

            dtext(cursor, y, color, temporary);

            cursor += 7;
            i++;
        }
        else
        {
            int bytes_to_copy = 1;

            if(c >= 0xF0)
                bytes_to_copy = 4;
            else if(c >= 0xE0)
                bytes_to_copy = 3;
            else if(c >= 0xC0)
                bytes_to_copy = 2;

            char temporary[5] = { 0 };

            for(int j = 0; j < bytes_to_copy; j++)
            {
                if(!text[i + j])
                    break;

                temporary[j] = text[i + j];
            }

            dtext(cursor, y, color, temporary);

            cursor += 7;
            i += bytes_to_copy;
        }
    }
}

/* --------------------------------------------------
   FRACTION RENDERING
   -------------------------------------------------- */

static void draw_fraction_expression(
    int x,
    int y,
    int color,
    const char *text
)
{
    const char *slash = strstr(text, " / ");

    if(!slash ||
       strchr(text, '[') ||
       strchr(text, ']') ||
       strstr(slash + 3, " / "))
    {
        draw_math_text(x, y, color, text);
        return;
    }

    char numerator[RESULT_SIZE];
    char denominator[RESULT_SIZE];
    char suffix[RESULT_SIZE];

    size_t numerator_length = slash - text;

    if(numerator_length >= sizeof(numerator))
        numerator_length = sizeof(numerator) - 1;

    memcpy(numerator, text, numerator_length);
    numerator[numerator_length] = '\0';

    const char *denominator_start = slash + 3;
    const char *suffix_start = strstr(denominator_start, " + ");

    if(suffix_start)
    {
        size_t denominator_length =
            suffix_start - denominator_start;

        if(denominator_length >= sizeof(denominator))
            denominator_length = sizeof(denominator) - 1;

        memcpy(
            denominator,
            denominator_start,
            denominator_length
        );

        denominator[denominator_length] = '\0';

        snprintf(
            suffix,
            sizeof(suffix),
            "%s",
            suffix_start
        );
    }
    else
    {
        snprintf(
            denominator,
            sizeof(denominator),
            "%s",
            denominator_start
        );

        suffix[0] = '\0';
    }

    int numerator_width = math_text_width(numerator);
    int denominator_width = math_text_width(denominator);

    int width = numerator_width > denominator_width
        ? numerator_width : denominator_width;

    if(width < 7)
        width = 7;

    int numerator_x =
        x + (width - numerator_width) / 2;

    int denominator_x =
        x + (width - denominator_width) / 2;

    draw_math_text(
        numerator_x,
        y - 7,
        color,
        numerator
    );

    dline(
        x,
        y + 3,
        x + width,
        y + 3,
        color
    );

    draw_math_text(
        denominator_x,
        y + 7,
        color,
        denominator
    );

    if(suffix[0])
    {
        draw_math_text(
            x + width + 7,
            y,
            color,
            suffix
        );
    }
}

/* --------------------------------------------------
   MATHEMATICAL EXPRESSION RENDERING
   -------------------------------------------------- */

static void draw_math_expression(
    int x,
    int y,
    int color,
    const char *text
)
{
    const char *equals = strstr(text, " = ");

    if(equals)
    {
        char left[RESULT_SIZE];

        size_t left_length = equals - text;

        if(left_length >= sizeof(left))
            left_length = sizeof(left) - 1;

        memcpy(left, text, left_length);
        left[left_length] = '\0';

        draw_math_text(
            x,
            y,
            color,
            left
        );

        int next_x =
            x + math_text_width(left) + 9;

        draw_math_text(
            next_x,
            y,
            color,
            "="
        );

        next_x += 14;

        draw_fraction_expression(
            next_x,
            y,
            color,
            equals + 3
        );

        return;
    }

    draw_fraction_expression(
        x,
        y,
        color,
        text
    );
}

static void draw_working_line(
    int x,
    int y,
    const char *line
)
{
    if((unsigned char)line[0] == 0xE2 &&
       (unsigned char)line[1] == 0x88 &&
       (unsigned char)line[2] == 0xab)
    {
        draw_integral_symbol(x + 3, y + 5);

        draw_math_expression(
            x + 17,
            y + 2,
            WHITE,
            line + 3
        );
    }
    else
    {
        draw_math_expression(
            x,
            y + 2,
            WHITE,
            line
        );
    }
}

/* --------------------------------------------------
   DISPLAY
   -------------------------------------------------- */

static void background(void)
{
    dclear(BG);
}

static void footer(void)
{
    drect(0, 190, 383, 191, BORDER);

    dtext(12, 201, CYAN, "F1-F6 SELECT");
    dtext(285, 201, WHITE, "EXIT");
}

static void button(int x, int y, int number)
{
    drect(x, y, x + 174, y + 39, PANEL);
    drect(x, y, x + 2, y + 39, CYAN);

    char label[] = "F1";
    label[1] = '1' + number;

    dtext(x + 9, y + 7, CYAN, label);
    dtext(x + 34, y + 7, WHITE, names[number]);
    dtext(x + 9, y + 23, MUTED, descriptions[number]);
}

static void menu(void)
{
    background();

    dtext(12, 10, CYAN, "MATHLAB");
    dtext(12, 28, MUTED, "MATHEMATICAL SYSTEM");

    button(12, 47, 0);
    button(198, 47, 1);
    button(12, 94, 2);
    button(198, 94, 3);
    button(12, 141, 4);
    button(198, 141, 5);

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

/* --------------------------------------------------
   INPUT
   -------------------------------------------------- */

static void append(const char *s)
{
    size_t used = strlen(input);

    if(used + strlen(s) >= INPUT_SIZE)
        return;

    strcat(input, s);
    show_result = 0;
}

static void remove_last(void)
{
    size_t n = strlen(input);

    if(n)
        input[n - 1] = '\0';

    show_result = 0;
}

static void input_key(int key, int shift)
{
    if(shift)
    {
        switch(key)
        {
            case KEY_DOT: append("="); break;
            case KEY_SQUARE: append("sqrt("); break;
            case KEY_LN: append("e^("); break;
            case KEY_LOG: append("10^("); break;

            default:
                input_key(key, 0);
                break;
        }

        return;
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
        case KEY_SQUARE: append("^2"); break;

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

/* --------------------------------------------------
   CALCULATIONS
   -------------------------------------------------- */

static void calculate(void)
{
    double answer;

    int root = parser_parse(&parser, input);

    if(root < 0)
    {
        snprintf(
            result_text,
            sizeof(result_text),
            "Invalid expression at %d",
            parser.error_position + 1
        );

        show_result = 1;
        return;
    }

    ParserStatus status =
        parser_evaluate(&parser, root, 2.0, &answer);

    if(status == PARSER_OK)
    {
        if(!isfinite(answer) ||
           fabs(answer) > 9000000000.0)
        {
            strcpy(result_text, "Result out of range");
        }
        else
        {
            long long scaled =
                (long long)(fabs(answer) * 1000000.0 + 0.5);

            long long whole = scaled / 1000000;
            long long fraction = scaled % 1000000;

            snprintf(
                result_text,
                sizeof(result_text),
                "Result: %s%lld.%06lld",
                answer < 0 ? "-" : "",
                whole,
                fraction
            );

            int length = strlen(result_text);

            while(length > 0 &&
                  result_text[length - 1] == '0')
            {
                result_text[--length] = '\0';
            }

            if(length > 0 &&
               result_text[length - 1] == '.')
            {
                result_text[--length] = '\0';
            }
        }
    }
    else if(status == PARSER_DIV_ZERO)
    {
        strcpy(result_text, "Division by zero");
    }
    else if(status == PARSER_DOMAIN)
    {
        strcpy(result_text, "Math domain error");
    }
    else
    {
        strcpy(result_text, "Evaluation failed");
    }

    show_result = 1;
}

static void differentiate(void)
{
    int root = parser_parse(&parser, input);

    if(root < 0)
    {
        snprintf(
            result_text,
            sizeof(result_text),
            "Invalid expression at %d",
            parser.error_position + 1
        );

        show_result = 1;
        return;
    }

    int derivative =
        parser_differentiate(&parser, root);

    if(derivative < 0)
    {
        strcpy(
            result_text,
            "Cannot differentiate expression"
        );

        show_result = 1;
        return;
    }

    if(!parser_format(
        &parser,
        derivative,
        result_text,
        sizeof(result_text)))
    {
        strcpy(result_text, "Result too complicated");
    }

    show_result = 1;
}

/* --------------------------------------------------
   EXPRESSION SCREENS
   -------------------------------------------------- */

static void draw_expression(void)
{
    background();

    dtext(12, 12, CYAN, "EXPRESSION EVALUATOR");
    dtext(12, 34, WHITE, "Enter an expression:");

    drect(12, 53, 371, 86, PANEL);

    dtext(
        18,
        64,
        WHITE,
        input[0] ? input : "Enter expression..."
    );

    dtext(12, 99, MUTED, "Evaluation value: x = 2");

    if(show_result)
    {
        dtext(12, 119, CYAN, "RESULT");
        dtext(12, 139, WHITE, result_text);
    }

    dtext(12, 168, MUTED, "EXE: calculate  DEL: erase");

    footer();
    dupdate();
}

static void draw_differentiation(void)
{
    background();

    dtext(12, 12, CYAN, "DIFFERENTIATION");
    dtext(12, 34, WHITE, "Enter f(x):");

    drect(12, 53, 371, 86, PANEL);

    dtext(
        18,
        64,
        WHITE,
        input[0] ? input : "Enter expression..."
    );

    if(show_result)
    {
        dtext(12, 108, CYAN, "RESULT");

        draw_math_expression(
            12,
            128,
            WHITE,
            result_text
        );
    }

    footer();
    dupdate();
}

/* --------------------------------------------------
   INTEGRATION MODE SELECTION
   -------------------------------------------------- */

static int choose_integral_mode(void)
{
    while(1)
    {
        background();

        dtext(12, 12, CYAN, "INTEGRATION");
        dtext(12, 40, WHITE, "Choose integration type:");

        drect(12, 65, 371, 105, PANEL);
        dtext(24, 78, CYAN, "F1");
        dtext(65, 78, WHITE, "Indefinite integral");

        drect(12, 115, 371, 155, PANEL);
        dtext(24, 128, CYAN, "F2");
        dtext(65, 128, WHITE, "Definite integral");

        dtext(12, 171, MUTED, "EXIT: return to menu");

        footer();
        dupdate();

        int key = getkey().key;

        if(key == KEY_F1)
            return 0;

        if(key == KEY_F2)
            return 1;

        if(key == KEY_EXIT)
            return -1;
    }
}

/* --------------------------------------------------
   INPUT PROMPT
   -------------------------------------------------- */

static void draw_input_prompt(
    const char *heading,
    const char *instruction
)
{
    background();

    dtext(12, 12, CYAN, heading);
    dtext(12, 39, WHITE, instruction);

    drect(12, 60, 371, 96, PANEL);

    dtext(
        18,
        72,
        WHITE,
        input[0] ? input : "Enter value..."
    );

    dtext(12, 120, MUTED, "EXE: confirm");
    dtext(12, 140, MUTED, "DEL: erase");
    dtext(12, 160, MUTED, "EXIT: cancel");

    footer();
    dupdate();
}

static int read_input(
    const char *heading,
    const char *instruction
)
{
    input[0] = '\0';

    while(1)
    {
        draw_input_prompt(heading, instruction);

        key_event_t event = getkey();
        int key = event.key;

        if(key == KEY_EXIT)
            return 0;

        if(key == KEY_EXE)
        {
            if(input[0])
                return 1;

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
            continue;
        }

        input_key(key, event.shift);
    }
}

static int read_bound(
    const char *heading,
    const char *instruction,
    double *value
)
{
    if(!read_input(heading, instruction))
        return 0;

    int root = parser_parse(&parser, input);

    if(root < 0)
        return 0;

    double answer;

    if(parser_evaluate(
        &parser,
        root,
        2.0,
        &answer
    ) != PARSER_OK)
    {
        return 0;
    }

    if(!isfinite(answer))
        return 0;

    *value = answer;

    return 1;
}

/* --------------------------------------------------
   INTEGRATION RESULT
   -------------------------------------------------- */

static void draw_integration_result(
    int scroll,
    int definite
)
{
    background();

    dtext(
        12,
        8,
        CYAN,
        definite ? "DEFINITE INTEGRAL" : "INDEFINITE INTEGRAL"
    );

    dtext(12, 29, MUTED, "ANSWER");

    /*
       Both answer types use the mathematical renderer.
       This allows fractions and superscripts to display.
    */

    draw_math_expression(
        12,
        48,
        WHITE,
        result_text
    );

    drect(12, 72, 371, 73, BORDER);
    dtext(12, 80, CYAN, "WORKING");

    int max_scroll =
        integral_working.count - WORKING_VISIBLE;

    if(max_scroll < 0)
        max_scroll = 0;

    if(scroll < 0)
        scroll = 0;

    if(scroll > max_scroll)
        scroll = max_scroll;

    for(int i = 0; i < WORKING_VISIBLE; i++)
    {
        int line = scroll + i;

        if(line >= integral_working.count)
            break;

        draw_working_line(
            12,
            WORKING_Y + i * WORKING_SPACING,
            integral_working.lines[line]
        );
    }

    if(integral_working.count > WORKING_VISIBLE)
    {
        char position[32];

        snprintf(
            position,
            sizeof(position),
            "%d-%d / %d",
            scroll + 1,
            scroll + WORKING_VISIBLE < integral_working.count
                ? scroll + WORKING_VISIBLE
                : integral_working.count,
            integral_working.count
        );

        dtext(285, 178, MUTED, position);
    }

    dtext(12, 178, MUTED, "UP/DOWN: scroll");

    footer();
    dupdate();
}

static void integration_result_screen(int definite)
{
    int scroll = 0;

    while(1)
    {
        draw_integration_result(scroll, definite);

        int key = getkey().key;

        if(key == KEY_EXIT)
            return;

        int max_scroll =
            integral_working.count - WORKING_VISIBLE;

        if(max_scroll < 0)
            max_scroll = 0;

        if(key == KEY_DOWN && scroll < max_scroll)
            scroll++;

        if(key == KEY_UP && scroll > 0)
            scroll--;
    }
}

/* --------------------------------------------------
   INTEGRATION
   -------------------------------------------------- */

static void integration_screen(void)
{
    int definite = choose_integral_mode();

    if(definite < 0)
        return;

    if(!read_input("INTEGRATION", "Enter f(x):"))
        return;

    char expression[INPUT_SIZE];

    strcpy(expression, input);

    double lower = 0.0;
    double upper = 0.0;

    if(definite)
    {
        if(!read_bound(
            "LOWER LIMIT",
            "Enter lower limit: ",
            &lower
        ))
        {
            background();

            dtext(12, 30, CYAN, "Invalid lower limit");
            dtext(12, 60, WHITE, "Press EXIT to return.");

            dupdate();

            while(getkey().key != KEY_EXIT)
                ;

            return;
        }

        if(!read_bound(
            "UPPER LIMIT",
            "Enter upper limit: ",
            &upper
        ))
        {
            background();

            dtext(12, 30, CYAN, "Invalid upper limit");
            dtext(12, 60, WHITE, "Press EXIT to return.");

            dupdate();

            while(getkey().key != KEY_EXIT)
                ;

            return;
        }
    }

    int root = parser_parse(&parser, expression);

    if(root < 0)
    {
        snprintf(
            result_text,
            sizeof(result_text),
            "Invalid expression at %d",
            parser.error_position + 1
        );

        memset(
            &integral_working,
            0,
            sizeof(integral_working)
        );

        integration_result_screen(definite);
        return;
    }

    if(definite)
    {
        double answer;

        if(!parser_integrate_definite(
            &parser,
            root,
            lower,
            upper,
            &integral_working,
            &answer
        ))
        {
            strcpy(
                result_text,
                "Cannot integrate expression"
            );

            integral_working.count = 0;
        }
        else
        {
            snprintf(
                result_text,
                sizeof(result_text),
                "%.8g",
                answer
            );
        }
    }
    else
    {
        int antiderivative =
            parser_integrate(
                &parser,
                root,
                &integral_working
            );

        if(antiderivative < 0)
        {
            strcpy(
                result_text,
                "Cannot integrate expression"
            );

            integral_working.count = 0;
        }
        else
        {
            char formatted[RESULT_SIZE];

            if(parser_format(
                &parser,
                antiderivative,
                formatted,
                sizeof(formatted)
            ))
            {
                snprintf(
                    result_text,
                    sizeof(result_text),
                    "%s + C",
                    formatted
                );
            }
            else
            {
                strcpy(
                    result_text,
                    "Result too complicated"
                );
            }
        }
    }

    integration_result_screen(definite);
}

/* --------------------------------------------------
   SCREEN LOOP
   -------------------------------------------------- */

static void expression_screen(int differentiation)
{
    input[0] = '\0';
    result_text[0] = '\0';
    show_result = 0;

    while(1)
    {
        if(differentiation)
            draw_differentiation();
        else
            draw_expression();

        key_event_t event = getkey();
        int key = event.key;

        if(key == KEY_EXIT)
            return;

        if(key == KEY_EXE)
        {
            if(input[0])
            {
                if(differentiation)
                    differentiate();
                else
                    calculate();
            }
            else
            {
                strcpy(
                    result_text,
                    "Enter an expression"
                );

                show_result = 1;
            }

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

        input_key(key, event.shift);
    }
}

static void module_screen(Module m)
{
    background();

    dtext(12, 12, CYAN, names[m]);

    drect(12, 39, 371, 40, BORDER);

    dtext(12, 56, WHITE, "MODULE STATUS");
    dtext(12, 81, MUTED, descriptions[m]);
    dtext(12, 119, WHITE, "Module under development.");
    dtext(12, 150, MUTED, "Press EXIT to return.");

    footer();
    dupdate();
}

/* --------------------------------------------------
   MAIN
   -------------------------------------------------- */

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
            expression_screen(0);
        }
        else if(selected == DIFFERENTIATE)
        {
            expression_screen(1);
        }
        else if(selected == INTEGRATE)
        {
            integration_screen();
        }
        else if(selected >= 0)
        {
            module_screen((Module)selected);

            while(getkey().key != KEY_EXIT)
                ;
        }
    }

    return 0;
}
