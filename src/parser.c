
#include "parser.h"

#include <ctype.h>
#include <math.h>
#include <stdlib.h>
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

static void spaces(Parser *p)
{
    while(isspace((unsigned char)p->input[p->position]))
        p->position++;
}

static int fail(Parser *p, int error)
{
    if(!p->error)
    {
        p->error = error;
        p->error_position = p->position;
    }

    return -1;
}

static int node(Parser *p, int type,
                int left, int right, double value)
{
    if(p->count >= PARSER_MAX_NODES)
        return fail(p, PARSER_LIMIT);

    int id = p->count++;

    p->nodes[id].type = type;
    p->nodes[id].left = left;
    p->nodes[id].right = right;
    p->nodes[id].function = 0;
    p->nodes[id].value = value;

    return id;
}

static int expression(Parser *p, int depth);
static int unary(Parser *p, int depth);

static int function_id(const char *name)
{
    if(!strcmp(name, "sin")) return F_SIN;
    if(!strcmp(name, "cos")) return F_COS;
    if(!strcmp(name, "tan")) return F_TAN;
    if(!strcmp(name, "ln")) return F_LN;
    if(!strcmp(name, "log")) return F_LOG;
    if(!strcmp(name, "exp")) return F_EXP;
    if(!strcmp(name, "sqrt")) return F_SQRT;
    if(!strcmp(name, "abs")) return F_ABS;

    return -1;
}

static int primary(Parser *p, int depth)
{
    if(depth > PARSER_MAX_DEPTH)
        return fail(p, PARSER_LIMIT);

    spaces(p);

    char c = p->input[p->position];

    if(c == '(')
    {
        p->position++;

        int result = expression(p, depth + 1);

        spaces(p);

        if(p->input[p->position] != ')')
            return fail(p, PARSER_SYNTAX);

        p->position++;

        return result;
    }

    if(isdigit((unsigned char)c) || c == '.')
    {
        char *end;

        double value = strtod(
            p->input + p->position, &end
        );

        if(end == p->input + p->position)
            return fail(p, PARSER_SYNTAX);

        p->position = (int)(end - p->input);

        return node(p, N_NUMBER, -1, -1, value);
    }

    if(isalpha((unsigned char)c))
    {
        char name[16];
        int length = 0;

        while(isalpha((unsigned char)p->input[p->position]))
        {
            if(length >= 15)
                return fail(p, PARSER_SYNTAX);

            name[length++] = (char)tolower(
                (unsigned char)p->input[p->position]
            );

            p->position++;
        }

        name[length] = '\0';

        if(!strcmp(name, "x"))
            return node(p, N_X, -1, -1, 0);

        if(!strcmp(name, "pi"))
            return node(p, N_NUMBER, -1, -1, 3.141592653589793);

        if(!strcmp(name, "e"))
            return node(p, N_NUMBER, -1, -1, 2.718281828459045);

        int f = function_id(name);

        if(f < 0)
            return fail(p, PARSER_SYNTAX);

        spaces(p);

        if(p->input[p->position] != '(')
            return fail(p, PARSER_SYNTAX);

        p->position++;

        int argument = expression(p, depth + 1);

        spaces(p);

        if(p->input[p->position] != ')')
            return fail(p, PARSER_SYNTAX);

        p->position++;

        int id = node(p, N_FUNC, argument, -1, 0);

        if(id >= 0)
            p->nodes[id].function = f;

        return id;
    }

    return fail(p, PARSER_SYNTAX);
}

static int power(Parser *p, int depth)
{
    int left = primary(p, depth + 1);

    if(left < 0)
        return -1;

    spaces(p);

    if(p->input[p->position] == '^')
    {
        p->position++;

        int right = unary(p, depth + 1);

        if(right < 0)
            return -1;

        return node(p, N_POW, left, right, 0);
    }

    return left;
}

static int unary(Parser *p, int depth)
{
    if(depth > PARSER_MAX_DEPTH)
        return fail(p, PARSER_LIMIT);

    spaces(p);

    char c = p->input[p->position];

    if(c == '+')
    {
        p->position++;
        return unary(p, depth + 1);
    }

    if(c == '-')
    {
        p->position++;

        int child = unary(p, depth + 1);

        if(child < 0)
            return -1;

        return node(p, N_NEG, child, -1, 0);
    }

    return power(p, depth + 1);
}

static int starts_primary(char c)
{
    return isdigit((unsigned char)c)
        || isalpha((unsigned char)c)
        || c == '.'
        || c == '(';
}

static int term(Parser *p, int depth)
{
    int left = unary(p, depth + 1);

    if(left < 0)
        return -1;

    while(!p->error)
    {
        spaces(p);

        char c = p->input[p->position];

        int operation;

        if(c == '*')
            operation = N_MUL;
        else if(c == '/')
            operation = N_DIV;
        else if(starts_primary(c))
            operation = N_MUL;
        else
            break;

        if(c == '*' || c == '/')
            p->position++;

        int right = unary(p, depth + 1);

        if(right < 0)
            return -1;

        left = node(p, operation, left, right, 0);

        if(left < 0)
            return -1;
    }

    return left;
}

static int expression(Parser *p, int depth)
{
    if(depth > PARSER_MAX_DEPTH)
        return fail(p, PARSER_LIMIT);

    int left = term(p, depth + 1);

    if(left < 0)
        return -1;

    while(!p->error)
    {
        spaces(p);

        char c = p->input[p->position];

        if(c != '+' && c != '-')
            break;

        p->position++;

        int right = term(p, depth + 1);

        if(right < 0)
            return -1;

        left = node(
            p,
            c == '+' ? N_ADD : N_SUB,
            left,
            right,
            0
        );

        if(left < 0)
            return -1;
    }

    return left;
}

int parser_parse(Parser *p, const char *input)
{
    p->input = input;
    p->position = 0;
    p->count = 0;
    p->error = 0;
    p->error_position = 0;

    int root = expression(p, 0);

    spaces(p);

    if(root < 0 || p->error)
        return -1;

    if(p->input[p->position] != '\0')
    {
        fail(p, PARSER_SYNTAX);
        return -1;
    }

    return root;
}

static ParserStatus evaluate(
    const Parser *p,
    int id,
    double x,
    double *out,
    int depth
)
{
    if(depth > PARSER_MAX_DEPTH)
        return PARSER_LIMIT;

    if(id < 0 || id >= p->count)
        return PARSER_SYNTAX;

    const ParserNode *n = &p->nodes[id];

    if(n->type == N_NUMBER)
    {
        *out = n->value;
        return PARSER_OK;
    }

    if(n->type == N_X)
    {
        *out = x;
        return PARSER_OK;
    }

    double a, b;

    ParserStatus status = evaluate(
        p, n->left, x, &a, depth + 1
    );

    if(status != PARSER_OK)
        return status;

    if(n->type == N_NEG)
    {
        *out = -a;
        return PARSER_OK;
    }

    if(n->type == N_FUNC)
    {
        switch(n->function)
        {
            case F_SIN:  *out = sin(a); break;
            case F_COS:  *out = cos(a); break;
            case F_TAN:  *out = tan(a); break;
            case F_LN:
                if(a <= 0) return PARSER_DOMAIN;
                *out = log(a);
                break;
            case F_LOG:
                if(a <= 0) return PARSER_DOMAIN;
                *out = log10(a);
                break;
            case F_EXP:  *out = exp(a); break;
            case F_SQRT:
                if(a < 0) return PARSER_DOMAIN;
                *out = sqrt(a);
                break;
            case F_ABS:  *out = fabs(a); break;
            default: return PARSER_SYNTAX;
        }

        return isfinite(*out) ? PARSER_OK : PARSER_DOMAIN;
    }

    status = evaluate(
        p, n->right, x, &b, depth + 1
    );

    if(status != PARSER_OK)
        return status;

    switch(n->type)
    {
        case N_ADD: *out = a + b; break;
        case N_SUB: *out = a - b; break;
        case N_MUL: *out = a * b; break;

        case N_DIV:
            if(b == 0)
                return PARSER_DIV_ZERO;
            *out = a / b;
            break;

        case N_POW:
            *out = pow(a, b);
            break;

        default:
            return PARSER_SYNTAX;
    }

    return isfinite(*out) ? PARSER_OK : PARSER_DOMAIN;
}

ParserStatus parser_evaluate(
    const Parser *p,
    int root,
    double x,
    double *result
)
{
    if(!result)
        return PARSER_SYNTAX;

    return evaluate(p, root, x, result, 0);
}
