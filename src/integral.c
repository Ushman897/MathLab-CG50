#include "parser.h"

#include <math.h>
#include <stdio.h>
#include <string.h>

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

static int add_node(Parser *p, int type, int left, int right,
                    double value, int function)
{
    if(p->count >= PARSER_MAX_NODES)
        return -1;

    int index = p->count++;

    p->nodes[index].type = type;
    p->nodes[index].left = left;
    p->nodes[index].right = right;
    p->nodes[index].value = value;
    p->nodes[index].function = function;

    return index;
}

static int number_node(Parser *p, double value)
{
    return add_node(p, N_NUMBER, -1, -1, value, 0);
}

static int x_node(Parser *p)
{
    return add_node(p, N_X, -1, -1, 0, 0);
}

static int binary_node(Parser *p, int type, int left, int right)
{
    return add_node(p, type, left, right, 0, 0);
}

static int function_node(Parser *p, int function, int child)
{
    return add_node(p, N_FUNC, child, -1, 0, function);
}

/* --------------------------------------------------
   INTEGRATION ENGINE
   -------------------------------------------------- */

static int integrate_node(Parser *p, int root, int depth)
{
    if(root < 0 || root >= p->count ||
       depth > PARSER_MAX_DEPTH)
        return -1;

    ParserNode n = p->nodes[root];

    if(n.type == N_NUMBER)
    {
        int x = x_node(p);
        int c = number_node(p, n.value);

        if(x < 0 || c < 0)
            return -1;

        return binary_node(p, N_MUL, c, x);
    }

    if(n.type == N_X)
    {
        int x = x_node(p);
        int two = number_node(p, 2);

        if(x < 0 || two < 0)
            return -1;

        int power = binary_node(p, N_POW, x, two);
        int divisor = number_node(p, 2);

        if(power < 0 || divisor < 0)
            return -1;

        return binary_node(p, N_DIV, power, divisor);
    }

    if(n.type == N_ADD || n.type == N_SUB)
    {
        int left = integrate_node(p, n.left, depth + 1);
        int right = integrate_node(p, n.right, depth + 1);

        if(left < 0 || right < 0)
            return -1;

        return binary_node(p, n.type, left, right);
    }

    if(n.type == N_NEG)
    {
        int child = integrate_node(p, n.left, depth + 1);

        if(child < 0)
            return -1;

        return add_node(p, N_NEG, child, -1, 0, 0);
    }

    if(n.type == N_MUL)
    {
        ParserNode a = p->nodes[n.left];
        ParserNode b = p->nodes[n.right];

        if(a.type == N_NUMBER)
        {
            int integrated =
                integrate_node(p, n.right, depth + 1);

            int constant = number_node(p, a.value);

            if(integrated < 0 || constant < 0)
                return -1;

            return binary_node(
                p, N_MUL, constant, integrated
            );
        }

        if(b.type == N_NUMBER)
        {
            int integrated =
                integrate_node(p, n.left, depth + 1);

            int constant = number_node(p, b.value);

            if(integrated < 0 || constant < 0)
                return -1;

            return binary_node(
                p, N_MUL, integrated, constant
            );
        }

        return -1;
    }

    if(n.type == N_DIV)
    {
        ParserNode denominator = p->nodes[n.right];

        if(denominator.type != N_NUMBER ||
           denominator.value == 0)
            return -1;

        int integrated =
            integrate_node(p, n.left, depth + 1);

        int divisor = number_node(p, denominator.value);

        if(integrated < 0 || divisor < 0)
            return -1;

        return binary_node(p, N_DIV, integrated, divisor);
    }

    if(n.type == N_POW)
    {
        ParserNode exponent = p->nodes[n.right];

        if(p->nodes[n.left].type != N_X ||
           exponent.type != N_NUMBER)
            return -1;

        double power_value = exponent.value;

        if(fabs(power_value + 1.0) < 1e-10)
        {
            int x = x_node(p);

            if(x < 0)
                return -1;

            int absolute = function_node(p, F_ABS, x);

            if(absolute < 0)
                return -1;

            return function_node(p, F_LN, absolute);
        }

        double new_power = power_value + 1.0;

        if(fabs(new_power) < 1e-10)
            return -1;

        int x = x_node(p);
        int power = number_node(p, new_power);
        int divisor = number_node(p, new_power);

        if(x < 0 || power < 0 || divisor < 0)
            return -1;

        int numerator = binary_node(p, N_POW, x, power);

        if(numerator < 0)
            return -1;

        return binary_node(p, N_DIV, numerator, divisor);
    }

    if(n.type == N_FUNC)
    {
        if(n.function == F_EXP &&
           p->nodes[n.left].type == N_X)
        {
            int x = x_node(p);

            if(x < 0)
                return -1;

            return function_node(p, F_EXP, x);
        }

        if(n.function == F_SIN &&
           p->nodes[n.left].type == N_X)
        {
            int x = x_node(p);

            if(x < 0)
                return -1;

            int cosine = function_node(p, F_COS, x);

            if(cosine < 0)
                return -1;

            return add_node(p, N_NEG, cosine, -1, 0, 0);
        }

        if(n.function == F_COS &&
           p->nodes[n.left].type == N_X)
        {
            int x = x_node(p);

            if(x < 0)
                return -1;

            return function_node(p, F_SIN, x);
        }
    }

    return -1;
}

/* --------------------------------------------------
   WORKING STORAGE
   -------------------------------------------------- */

static void add_line(
    IntegralWorking *working,
    const char *line
)
{
    if(working->count >= INTEGRAL_MAX_STEPS)
        return;

    snprintf(
        working->lines[working->count],
        INTEGRAL_STEP_SIZE,
        "%s",
        line
    );

    working->count++;
}

/* --------------------------------------------------
   NUMBER FORMATTING
   -------------------------------------------------- */

/*
   Avoids floating-point printf formats such as %g,
   which may not be supported correctly by the
   calculator's C library.

   Outputs up to six decimal places and removes
   unnecessary trailing zeroes.
*/

static void format_number(
    double value,
    char *buffer,
    size_t size
)
{
    if(size == 0)
        return;

    if(!isfinite(value))
    {
        snprintf(buffer, size, "Error");
        return;
    }

    if(fabs(value) < 0.0000005)
        value = 0;

    if(fabs(value) > 9000000000.0)
    {
        snprintf(buffer, size, "Out of range");
        return;
    }

    int negative = value < 0;

    double absolute = fabs(value);

    long long scaled =
        (long long)(absolute * 1000000.0 + 0.5);

    long long whole = scaled / 1000000;
    long long fraction = scaled % 1000000;

    if(fraction == 0)
    {
        snprintf(
            buffer,
            size,
            "%s%lld",
            negative ? "-" : "",
            whole
        );

        return;
    }

    char decimal[16];

    snprintf(
        decimal,
        sizeof(decimal),
        "%06lld",
        fraction
    );

    int length = strlen(decimal);

    while(length > 0 && decimal[length - 1] == '0')
        decimal[--length] = '\0';

    snprintf(
        buffer,
        size,
        "%s%lld.%s",
        negative ? "-" : "",
        whole,
        decimal
    );
}

/* --------------------------------------------------
   SUBSTITUTE X WITH A NUMBER
   -------------------------------------------------- */

static int substitute_x(
    const char *source,
    double value,
    char *destination,
    size_t size
)
{
    char number[32];

    format_number(
        value,
        number,
        sizeof(number)
    );

    size_t used = 0;
    size_t number_length = strlen(number);

    for(size_t i = 0; source[i] != '\0';)
    {
        if(source[i] == 'x')
        {
            if(used + number_length >= size)
                return 0;

            memcpy(
                destination + used,
                number,
                number_length
            );

            used += number_length;
            i++;
        }
        else
        {
            if(used + 1 >= size)
                return 0;

            destination[used++] = source[i++];
        }
    }

    destination[used] = '\0';

    return 1;
}

/* --------------------------------------------------
   INDEFINITE INTEGRATION
   -------------------------------------------------- */

int parser_integrate(
    Parser *parser,
    int root,
    IntegralWorking *working
)
{
    if(!parser || !working)
        return -1;

    memset(working, 0, sizeof(*working));

    int result = integrate_node(parser, root, 0);

    if(result < 0)
    {
        working->success = 0;
        return -1;
    }

    char original[INTEGRAL_STEP_SIZE / 2];
    char antiderivative[INTEGRAL_STEP_SIZE / 2];
    char line[INTEGRAL_STEP_SIZE];

    if(!parser_format(
        parser,
        root,
        original,
        sizeof(original)
    ))
    {
        working->success = 0;
        return -1;
    }

    if(!parser_format(
        parser,
        result,
        antiderivative,
        sizeof(antiderivative)
    ))
    {
        working->success = 0;
        return -1;
    }

    snprintf(
        line,
        sizeof(line),
        "∫ %s dx = %s + C",
        original,
        antiderivative
    );

    add_line(working, line);

    working->success = 1;
    working->technique = INTEGRAL_TECHNIQUE_POWER;

    return result;
}

/* --------------------------------------------------
   DEFINITE INTEGRATION
   -------------------------------------------------- */

int parser_integrate_definite(
    Parser *parser,
    int root,
    double lower,
    double upper,
    IntegralWorking *working,
    double *result
)
{
    if(!parser || !working || !result)
        return 0;

    int antiderivative = parser_integrate(
        parser,
        root,
        working
    );

    if(antiderivative < 0)
        return 0;

    double upper_value;
    double lower_value;

    if(parser_evaluate(
        parser,
        antiderivative,
        upper,
        &upper_value
    ) != PARSER_OK)
    {
        return 0;
    }

    if(parser_evaluate(
        parser,
        antiderivative,
        lower,
        &lower_value
    ) != PARSER_OK)
    {
        return 0;
    }

    *result = upper_value - lower_value;

    char expression[INTEGRAL_STEP_SIZE / 2];
    char upper_expression[INTEGRAL_STEP_SIZE / 2];
    char lower_expression[INTEGRAL_STEP_SIZE / 2];

    char line[INTEGRAL_STEP_SIZE];

    char lower_text[32];
    char upper_text[32];

    char upper_value_text[32];
    char lower_value_text[32];
    char result_text[32];

    if(!parser_format(
        parser,
        antiderivative,
        expression,
        sizeof(expression)
    ))
    {
        return 0;
    }

    if(!substitute_x(
        expression,
        upper,
        upper_expression,
        sizeof(upper_expression)
    ))
    {
        return 0;
    }

    if(!substitute_x(
        expression,
        lower,
        lower_expression,
        sizeof(lower_expression)
    ))
    {
        return 0;
    }

    format_number(
        lower,
        lower_text,
        sizeof(lower_text)
    );

    format_number(
        upper,
        upper_text,
        sizeof(upper_text)
    );

    format_number(
        upper_value,
        upper_value_text,
        sizeof(upper_value_text)
    );

    format_number(
        lower_value,
        lower_value_text,
        sizeof(lower_value_text)
    );

    format_number(
        *result,
        result_text,
        sizeof(result_text)
    );

    /* Antiderivative with limits. */

    snprintf(
        line,
        sizeof(line),
        "[%s] from %s to %s",
        expression,
        lower_text,
        upper_text
    );

    add_line(working, line);

    /* Substitute upper and lower limits. */

    snprintf(
        line,
        sizeof(line),
        "= (%s) - (%s)",
        upper_expression,
        lower_expression
    );

    add_line(working, line);

    /* Evaluate both terms. */

    snprintf(
        line,
        sizeof(line),
        "= %s - %s",
        upper_value_text,
        lower_value_text
    );

    add_line(working, line);

    /* Final numerical answer. */

    snprintf(
        line,
        sizeof(line),
        "= %s",
        result_text
    );

    add_line(working, line);

    working->numerical_result = *result;
    working->has_numerical_result = 1;
    working->success = 1;

    return 1;
}
