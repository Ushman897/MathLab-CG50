
#include "parser.h"

#include <ctype.h>
#include <math.h>
#include <stdio.h>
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

static int make_node(Parser *p, int type, int left, int right,
                     int function, double value)
{
    if(p->count >= PARSER_MAX_NODES)
    {
        p->error = PARSER_LIMIT;
        return -1;
    }

    int n = p->count++;

    p->nodes[n].type = type;
    p->nodes[n].left = left;
    p->nodes[n].right = right;
    p->nodes[n].function = function;
    p->nodes[n].value = value;

    return n;
}

static int number(Parser *p, double value)
{
    return make_node(p, N_NUMBER, -1, -1, 0, value);
}

static int binary(Parser *p, int type, int a, int b)
{
    if(a < 0 || b < 0) return -1;
    return make_node(p, type, a, b, 0, 0);
}

static int unary(Parser *p, int type, int a)
{
    if(a < 0) return -1;
    return make_node(p, type, a, -1, 0, 0);
}

static int function_node(Parser *p, int function, int a)
{
    if(a < 0) return -1;
    return make_node(p, N_FUNC, a, -1, function, 0);
}

static void skip_spaces(Parser *p)
{
    while(isspace((unsigned char)p->input[p->position]))
        p->position++;
}

static int parse_expression(Parser *p, int depth);
static int parse_term(Parser *p, int depth);
static int parse_unary(Parser *p, int depth);
static int parse_power(Parser *p, int depth);
static int parse_primary(Parser *p, int depth);

static int parse_primary(Parser *p, int depth)
{
    if(depth > PARSER_MAX_DEPTH)
    {
        p->error = PARSER_LIMIT;
        return -1;
    }

    skip_spaces(p);

    char c = p->input[p->position];

    if(c == '\0')
    {
        p->error = PARSER_SYNTAX;
        return -1;
    }

    if(c == '(')
    {
        p->position++;

        int result = parse_expression(p, depth + 1);

        skip_spaces(p);

        if(p->input[p->position] != ')')
        {
            p->error = PARSER_SYNTAX;
            p->error_position = p->position;
            return -1;
        }

        p->position++;
        return result;
    }

    if(isdigit((unsigned char)c) || c == '.')
    {
        char *end;
        double value = strtod(p->input + p->position, &end);

        if(end == p->input + p->position)
        {
            p->error = PARSER_SYNTAX;
            return -1;
        }

        p->position = (int)(end - p->input);
        return number(p, value);
    }

    if(isalpha((unsigned char)c))
    {
        char name[16];
        int length = 0;

        while(isalpha((unsigned char)p->input[p->position]))
        {
            if(length < 15)
                name[length++] = (char)tolower(
                    (unsigned char)p->input[p->position]);

            p->position++;
        }

        name[length] = '\0';

        if(strcmp(name, "x") == 0)
            return make_node(p, N_X, -1, -1, 0, 0);

        if(strcmp(name, "pi") == 0)
            return number(p, 3.14159265358979323846);

        if(strcmp(name, "e") == 0)
            return number(p, 2.71828182845904523536);

        int fn = -1;

        if(strcmp(name, "sin") == 0) fn = F_SIN;
        else if(strcmp(name, "cos") == 0) fn = F_COS;
        else if(strcmp(name, "tan") == 0) fn = F_TAN;
        else if(strcmp(name, "ln") == 0) fn = F_LN;
        else if(strcmp(name, "log") == 0) fn = F_LOG;
        else if(strcmp(name, "exp") == 0) fn = F_EXP;
        else if(strcmp(name, "sqrt") == 0) fn = F_SQRT;
        else if(strcmp(name, "abs") == 0) fn = F_ABS;

        if(fn < 0)
        {
            p->error = PARSER_SYNTAX;
            p->error_position = p->position - length;
            return -1;
        }

        skip_spaces(p);

        int argument;

        if(p->input[p->position] == '(')
        {
            p->position++;
            argument = parse_expression(p, depth + 1);

            skip_spaces(p);

            if(p->input[p->position] != ')')
            {
                p->error = PARSER_SYNTAX;
                p->error_position = p->position;
                return -1;
            }

            p->position++;
        }
        else
        {
            argument = parse_unary(p, depth + 1);
        }

        return function_node(p, fn, argument);
    }

    p->error = PARSER_SYNTAX;
    p->error_position = p->position;
    return -1;
}

static int parse_power(Parser *p, int depth)
{
    int left = parse_primary(p, depth + 1);

    if(left < 0) return -1;

    skip_spaces(p);

    if(p->input[p->position] == '^')
    {
        p->position++;

        int right = parse_unary(p, depth + 1);
        return binary(p, N_POW, left, right);
    }

    return left;
}

static int parse_unary(Parser *p, int depth)
{
    if(depth > PARSER_MAX_DEPTH)
    {
        p->error = PARSER_LIMIT;
        return -1;
    }

    skip_spaces(p);

    if(p->input[p->position] == '+')
    {
        p->position++;
        return parse_unary(p, depth + 1);
    }

    if(p->input[p->position] == '-')
    {
        p->position++;
        return unary(p, N_NEG, parse_unary(p, depth + 1));
    }

    return parse_power(p, depth + 1);
}

static int starts_primary(char c)
{
    return isdigit((unsigned char)c) ||
           isalpha((unsigned char)c) ||
           c == '.' || c == '(';
}

static int parse_term(Parser *p, int depth)
{
    int left = parse_unary(p, depth + 1);

    if(left < 0) return -1;

    while(1)
    {
        skip_spaces(p);

        char c = p->input[p->position];
        int type;

        if(c == '*') type = N_MUL;
        else if(c == '/') type = N_DIV;
        else if(starts_primary(c)) type = N_MUL;
        else break;

        if(c == '*' || c == '/')
            p->position++;

        int right = parse_unary(p, depth + 1);
        left = binary(p, type, left, right);

        if(left < 0) return -1;
    }

    return left;
}

static int parse_expression(Parser *p, int depth)
{
    int left = parse_term(p, depth + 1);

    if(left < 0) return -1;

    while(1)
    {
        skip_spaces(p);

        char c = p->input[p->position];

        if(c != '+' && c != '-') break;

        p->position++;

        int right = parse_term(p, depth + 1);
        left = binary(p, c == '+' ? N_ADD : N_SUB, left, right);

        if(left < 0) return -1;
    }

    return left;
}

int parser_parse(Parser *p, const char *input)
{
    p->input = input;
    p->position = 0;
    p->count = 0;
    p->error = PARSER_OK;
    p->error_position = 0;

    int root = parse_expression(p, 0);

    skip_spaces(p);

    if(root < 0 || p->input[p->position] != '\0')
    {
        if(p->error == PARSER_OK)
        {
            p->error = PARSER_SYNTAX;
            p->error_position = p->position;
        }

        return -1;
    }

    return root;
}

static ParserStatus evaluate_node(const Parser *p, int n,
                                  double x, double *result, int depth)
{
    if(n < 0 || n >= p->count || depth > PARSER_MAX_DEPTH)
        return PARSER_SYNTAX;

    const ParserNode *node = &p->nodes[n];
    double a, b;

    if(node->type == N_NUMBER)
    {
        *result = node->value;
        return PARSER_OK;
    }

    if(node->type == N_X)
    {
        *result = x;
        return PARSER_OK;
    }

    ParserStatus status = evaluate_node(
        p, node->left, x, &a, depth + 1);

    if(status != PARSER_OK) return status;

    if(node->type == N_NEG)
    {
        *result = -a;
        return PARSER_OK;
    }

    if(node->type == N_FUNC)
    {
        switch(node->function)
        {
            case F_SIN: *result = sin(a); break;
            case F_COS: *result = cos(a); break;
            case F_TAN: *result = tan(a); break;

            case F_LN:
                if(a <= 0) return PARSER_DOMAIN;
                *result = log(a);
                break;

            case F_LOG:
                if(a <= 0) return PARSER_DOMAIN;
                *result = log10(a);
                break;

            case F_EXP: *result = exp(a); break;

            case F_SQRT:
                if(a < 0) return PARSER_DOMAIN;
                *result = sqrt(a);
                break;

            case F_ABS: *result = fabs(a); break;
            default: return PARSER_SYNTAX;
        }

        return isfinite(*result) ? PARSER_OK : PARSER_DOMAIN;
    }

    status = evaluate_node(
        p, node->right, x, &b, depth + 1);

    if(status != PARSER_OK) return status;

    switch(node->type)
    {
        case N_ADD: *result = a + b; break;
        case N_SUB: *result = a - b; break;
        case N_MUL: *result = a * b; break;

        case N_DIV:
            if(b == 0) return PARSER_DIV_ZERO;
            *result = a / b;
            break;

        case N_POW:
            if(a == 0 && b < 0) return PARSER_DIV_ZERO;
            *result = pow(a, b);
            break;

        default:
            return PARSER_SYNTAX;
    }

    return isfinite(*result) ? PARSER_OK : PARSER_DOMAIN;
}

ParserStatus parser_evaluate(const Parser *p, int root,
                             double x, double *result)
{
    return evaluate_node(p, root, x, result, 0);
}

/* Symbolic differentiation */

static int differentiate_node(Parser *p, int n, int depth)
{
    if(n < 0 || n >= p->count || depth > PARSER_MAX_DEPTH)
    {
        p->error = PARSER_LIMIT;
        return -1;
    }

    ParserNode original = p->nodes[n];

    int a = original.left;
    int b = original.right;
    int da, db;
    int one, two;

    switch(original.type)
    {
        case N_NUMBER:
            return number(p, 0);

        case N_X:
            return number(p, 1);

        case N_NEG:
            da = differentiate_node(p, a, depth + 1);
            return unary(p, N_NEG, da);

        case N_ADD:
        case N_SUB:
            da = differentiate_node(p, a, depth + 1);
            db = differentiate_node(p, b, depth + 1);
            return binary(p, original.type, da, db);

        case N_MUL:
            da = differentiate_node(p, a, depth + 1);
            db = differentiate_node(p, b, depth + 1);

            one = binary(p, N_MUL, da, b);
            two = binary(p, N_MUL, a, db);

            return binary(p, N_ADD, one, two);

        case N_DIV:
            da = differentiate_node(p, a, depth + 1);
            db = differentiate_node(p, b, depth + 1);

            one = binary(p, N_MUL, da, b);
            two = binary(p, N_MUL, a, db);

            one = binary(p, N_SUB, one, two);
            two = number(p, 2);
            two = binary(p, N_POW, b, two);

            return binary(p, N_DIV, one, two);

        case N_POW:
            da = differentiate_node(p, a, depth + 1);

            if(p->nodes[b].type == N_NUMBER)
            {
                double exponent = p->nodes[b].value;

                one = number(p, exponent);
                two = number(p, exponent - 1);

                two = binary(p, N_POW, a, two);
                one = binary(p, N_MUL, one, two);

                return binary(p, N_MUL, one, da);
            }

            db = differentiate_node(p, b, depth + 1);

            one = function_node(p, F_LN, a);
            one = binary(p, N_MUL, db, one);

            two = binary(p, N_DIV, da, a);
            two = binary(p, N_MUL, b, two);

            one = binary(p, N_ADD, one, two);

            two = binary(p, N_POW, a, b);

            return binary(p, N_MUL, two, one);

        case N_FUNC:
            da = differentiate_node(p, a, depth + 1);

            switch(original.function)
            {
                case F_SIN:
                    one = function_node(p, F_COS, a);
                    return binary(p, N_MUL, one, da);

                case F_COS:
                    one = function_node(p, F_SIN, a);
                    one = unary(p, N_NEG, one);
                    return binary(p, N_MUL, one, da);

                case F_TAN:
                    one = function_node(p, F_COS, a);
                    two = number(p, 2);
                    one = binary(p, N_POW, one, two);
                    one = binary(p, N_DIV, number(p, 1), one);
                    return binary(p, N_MUL, one, da);

                case F_LN:
                    return binary(p, N_DIV, da, a);

                case F_LOG:
                    one = number(p, 10);
                    one = function_node(p, F_LN, one);
                    two = binary(p, N_MUL, a, one);
                    return binary(p, N_DIV, da, two);

                case F_EXP:
                    one = function_node(p, F_EXP, a);
                    return binary(p, N_MUL, one, da);

                case F_SQRT:
                    one = function_node(p, F_SQRT, a);
                    two = number(p, 2);
                    two = binary(p, N_MUL, two, one);
                    return binary(p, N_DIV, da, two);

                default:
                    p->error = PARSER_SYNTAX;
                    return -1;
            }
    }

    p->error = PARSER_SYNTAX;
    return -1;
}

int parser_differentiate(Parser *p, int root)
{
    if(root < 0 || root >= p->count)
        return -1;

    p->error = PARSER_OK;

    int result = differentiate_node(p, root, 0);

    if(result < 0)
        return -1;

    return result;
}

/* Expression formatting */

static int format_number(char *buffer, size_t size, double value)
{
    if(!isfinite(value) || fabs(value) > 9000000000.0)
        return 0;

    int negative = value < 0;

    long long scaled =
        (long long)(fabs(value) * 1000000.0 + 0.5);

    long long whole = scaled / 1000000;
    long long fraction = scaled % 1000000;

    if(fraction == 0)
    {
        snprintf(buffer, size, "%s%lld",
                 negative ? "-" : "", whole);
        return 1;
    }

    char decimal[16];

    snprintf(decimal, sizeof(decimal), "%06lld", fraction);

    int length = (int)strlen(decimal);

    while(length > 0 && decimal[length - 1] == '0')
        decimal[--length] = '\0';

    snprintf(buffer, size, "%s%lld.%s",
             negative ? "-" : "", whole, decimal);

    return 1;
}

static int precedence(const ParserNode *node)
{
    switch(node->type)
    {
        case N_ADD:
        case N_SUB: return 1;
        case N_MUL:
        case N_DIV: return 2;
        case N_NEG: return 3;
        case N_POW: return 4;
        default: return 5;
    }
}

static int append_text(char *buffer, size_t size,
                       size_t *used, const char *text)
{
    size_t length = strlen(text);

    if(*used + length >= size)
        return 0;

    memcpy(buffer + *used, text, length);
    *used += length;
    buffer[*used] = '\0';

    return 1;
}

static int format_node(const Parser *p, int n, char *buffer,
                       size_t size, size_t *used,
                       int parent_precedence, int depth)
{
    if(n < 0 || n >= p->count || depth > PARSER_MAX_DEPTH)
        return 0;

    const ParserNode *node = &p->nodes[n];
    int own = precedence(node);
    int parentheses = own < parent_precedence;

    if(parentheses && !append_text(buffer, size, used, "("))
        return 0;

    char temp[48];

    switch(node->type)
    {
        case N_NUMBER:
            if(!format_number(temp, sizeof(temp), node->value))
                return 0;

            if(!append_text(buffer, size, used, temp))
                return 0;

            break;

        case N_X:
            if(!append_text(buffer, size, used, "x")) return 0;
            break;

        case N_NEG:
            if(!append_text(buffer, size, used, "-")) return 0;

            if(!format_node(p, node->left, buffer, size, used,
                            own, depth + 1)) return 0;

            break;

        case N_FUNC:
        {
            const char *name = "unknown";

            switch(node->function)
            {
                case F_SIN: name = "sin"; break;
                case F_COS: name = "cos"; break;
                case F_TAN: name = "tan"; break;
                case F_LN: name = "ln"; break;
                case F_LOG: name = "log"; break;
                case F_EXP: name = "exp"; break;
                case F_SQRT: name = "sqrt"; break;
                case F_ABS: name = "abs"; break;
            }

            if(!append_text(buffer, size, used, name)) return 0;
            if(!append_text(buffer, size, used, "(")) return 0;

            if(!format_node(p, node->left, buffer, size, used,
                            0, depth + 1)) return 0;

            if(!append_text(buffer, size, used, ")")) return 0;

            break;
        }

        default:
        {
            const char *op = "?";

            switch(node->type)
            {
                case N_ADD: op = " + "; break;
                case N_SUB: op = " - "; break;
                case N_MUL: op = " * "; break;
                case N_DIV: op = " / "; break;
                case N_POW: op = "^"; break;
            }

            if(!format_node(p, node->left, buffer, size, used,
                            own, depth + 1)) return 0;

            if(!append_text(buffer, size, used, op)) return 0;

            int right_precedence = own;

            if(node->type == N_SUB || node->type == N_DIV)
                right_precedence++;

            if(!format_node(p, node->right, buffer, size, used,
                            right_precedence, depth + 1)) return 0;

            break;
        }
    }

    if(parentheses && !append_text(buffer, size, used, ")"))
        return 0;

    return 1;
}

int parser_format(const Parser *p, int root,
                  char *buffer, size_t buffer_size)
{
    if(!buffer || buffer_size == 0)
        return 0;

    buffer[0] = '\0';

    size_t used = 0;

    return format_node(p, root, buffer, buffer_size,
                       &used, 0, 0);
}
