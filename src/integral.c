#include "parser.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

/* Node types - must match parser.c */

enum {
    N_NUMBER,
    N_X,
    N_ADD,
    N_SUB,
    N_MUL,
    N_DIV,
    N_POW,
    N_NEG,
    N_FUNC
};

/* Function types - must match parser.c */

enum {
    F_SIN,
    F_COS,
    F_TAN,
    F_LN,
    F_LOG,
    F_EXP,
    F_SQRT,
    F_ABS
};

/* Create a node */

static int make_node(
    Parser *p,
    int type,
    int left,
    int right,
    int function,
    double value
) {
    if (p->count >= PARSER_MAX_NODES)
        return -1;

    int index = p->count++;

    p->nodes[index].type = type;
    p->nodes[index].left = left;
    p->nodes[index].right = right;
    p->nodes[index].function = function;
    p->nodes[index].value = value;

    return index;
}

static int make_number(Parser *p, double value)
{
    return make_node(p, N_NUMBER, -1, -1, 0, value);
}

static int make_binary(Parser *p, int type, int left, int right)
{
    if (left < 0 || right < 0)
        return -1;

    return make_node(p, type, left, right, 0, 0);
}

static int make_function(Parser *p, int function, int argument)
{
    if (argument < 0)
        return -1;

    return make_node(p, N_FUNC, argument, -1, function, 0);
}

/* Add a line to the working */

static void add_step(IntegralWorking *working, const char *line)
{
    if (working->count >= INTEGRAL_MAX_STEPS)
        return;

    snprintf(
        working->lines[working->count],
        INTEGRAL_STEP_SIZE,
        "%s",
        line
    );

    working->count++;
}

/* Format an expression */

static int format_expression(
    const Parser *p,
    int root,
    char *buffer,
    size_t size
) {
    if (root < 0 || size == 0)
        return 0;

    return parser_format(p, root, buffer, size);
}

/* Check node types */

static int is_number(const Parser *p, int node)
{
    return node >= 0 &&
           node < p->count &&
           p->nodes[node].type == N_NUMBER;
}

static int is_x(const Parser *p, int node)
{
    return node >= 0 &&
           node < p->count &&
           p->nodes[node].type == N_X;
}

/* Build a product */

static int make_product(Parser *p, int a, int b)
{
    return make_binary(p, N_MUL, a, b);
}

/* Integration engine */

static int integrate_node(Parser *p, int node)
{
    if (node < 0 || node >= p->count)
        return -1;

    ParserNode current = p->nodes[node];

    /* Constant */

    if (current.type == N_NUMBER) {
        int x = make_node(p, N_X, -1, -1, 0, 0);

        return make_product(
            p,
            make_number(p, current.value),
            x
        );
    }

    /* x */

    if (current.type == N_X) {
        int x = make_node(p, N_X, -1, -1, 0, 0);
        int power = make_number(p, 2);
        int numerator = make_binary(p, N_POW, x, power);

        return make_binary(
            p,
            N_DIV,
            numerator,
            make_number(p, 2)
        );
    }

    /* Addition */

    if (current.type == N_ADD) {
        int left = integrate_node(p, current.left);
        int right = integrate_node(p, current.right);

        return make_binary(p, N_ADD, left, right);
    }

    /* Subtraction */

    if (current.type == N_SUB) {
        int left = integrate_node(p, current.left);
        int right = integrate_node(p, current.right);

        return make_binary(p, N_SUB, left, right);
    }

    /* Constant multiplication */

    if (current.type == N_MUL) {
        int coefficient = -1;
        int expression = -1;

        if (is_number(p, current.left)) {
            coefficient = current.left;
            expression = current.right;
        }
        else if (is_number(p, current.right)) {
            coefficient = current.right;
            expression = current.left;
        }

        if (coefficient >= 0) {
            int integrated = integrate_node(p, expression);

            if (integrated < 0)
                return -1;

            int number = make_number(
                p,
                p->nodes[coefficient].value
            );

            return make_product(p, number, integrated);
        }

        return -1;
    }

    /* Division by a constant */

    if (current.type == N_DIV && is_number(p, current.right)) {
        double divisor = p->nodes[current.right].value;

        if (fabs(divisor) < 1e-12)
            return -1;

        int integrated = integrate_node(p, current.left);

        if (integrated < 0)
            return -1;

        return make_binary(
            p,
            N_DIV,
            integrated,
            make_number(p, divisor)
        );
    }

    /* Powers of x */

    if (current.type == N_POW &&
        is_x(p, current.left) &&
        is_number(p, current.right)) {

        double exponent = p->nodes[current.right].value;

        /* Integral of x^-1 */

        if (fabs(exponent + 1.0) < 1e-12) {
            int x = make_node(p, N_X, -1, -1, 0, 0);
            int absolute = make_function(p, F_ABS, x);

            return make_function(p, F_LN, absolute);
        }

        /* Power rule */

        double new_exponent = exponent + 1.0;

        int x = make_node(p, N_X, -1, -1, 0, 0);
        int power = make_number(p, new_exponent);

        int numerator = make_binary(p, N_POW, x, power);

        return make_binary(
            p,
            N_DIV,
            numerator,
            make_number(p, new_exponent)
        );
    }

    /* Basic functions */

    if (current.type == N_FUNC && is_x(p, current.left)) {

        int x;

        switch (current.function) {

            case F_EXP:
                x = make_node(p, N_X, -1, -1, 0, 0);
                return make_function(p, F_EXP, x);

            case F_SIN:
                x = make_node(p, N_X, -1, -1, 0, 0);

                return make_node(
                    p,
                    N_NEG,
                    make_function(p, F_COS, x),
                    -1,
                    0,
                    0
                );

            case F_COS:
                x = make_node(p, N_X, -1, -1, 0, 0);
                return make_function(p, F_SIN, x);

            default:
                return -1;
        }
    }

    /* Unsupported expression */

    return -1;
}

/* Indefinite integration */

int parser_integrate(
    Parser *p,
    int root,
    IntegralWorking *working
) {
    if (!p || !working || root < 0 || root >= p->count)
        return -1;

    memset(working, 0, sizeof(*working));

    char original[INTEGRAL_STEP_SIZE];
    char answer[INTEGRAL_STEP_SIZE];
    char line[INTEGRAL_STEP_SIZE];

    if (!format_expression(p, root, original, sizeof(original)))
        return -1;

    int result = integrate_node(p, root);

    if (result < 0)
        return -1;

    if (!format_expression(p, result, answer, sizeof(answer)))
        return -1;

    snprintf(
        line,
        sizeof(line),
        "INT(%s) = %s + C",
        original,
        answer
    );

    add_step(working, line);

    working->success = 1;
    working->technique = INTEGRAL_TECHNIQUE_POWER;

    return result;
}

/* Definite integration */

int parser_integrate_definite(
    Parser *p,
    int root,
    double lower,
    double upper,
    IntegralWorking *working,
    double *result
) {
    if (!p || !working || !result)
        return 0;

    int antiderivative = parser_integrate(p, root, working);

    if (antiderivative < 0)
        return 0;

    double upper_value;
    double lower_value;

    if (parser_evaluate(
        p,
        antiderivative,
        upper,
        &upper_value
    ) != PARSER_OK)
        return 0;

    if (parser_evaluate(
        p,
        antiderivative,
        lower,
        &lower_value
    ) != PARSER_OK)
        return 0;

    *result = upper_value - lower_value;

    char line[INTEGRAL_STEP_SIZE];

    snprintf(
        line,
        sizeof(line),
        "%.8g - %.8g = %.8g",
        upper_value,
        lower_value,
        *result
    );

    add_step(working, line);

    working->numerical_result = *result;
    working->has_numerical_result = 1;
    working->success = 1;

    return 1;
}
