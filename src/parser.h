
#ifndef MATHLAB_PARSER_H
#define MATHLAB_PARSER_H

#include <stddef.h>

#define PARSER_MAX_NODES 256
#define PARSER_MAX_DEPTH 48

#define INTEGRAL_MAX_STEPS 64
#define INTEGRAL_STEP_SIZE 192

typedef enum {
    PARSER_OK = 0,
    PARSER_SYNTAX,
    PARSER_LIMIT,
    PARSER_DOMAIN,
    PARSER_DIV_ZERO
} ParserStatus;

typedef struct {
    int type;
    int left;
    int right;
    int function;
    double value;
} ParserNode;

typedef struct {
    const char *input;
    int position;
    int count;
    int error;
    int error_position;
    ParserNode nodes[PARSER_MAX_NODES];
} Parser;

/* Integration working storage */

typedef struct {
    char lines[INTEGRAL_MAX_STEPS][INTEGRAL_STEP_SIZE];
    int count;
    int scroll;
    int success;
    int technique;
    double numerical_result;
    int has_numerical_result;
} IntegralWorking;

typedef enum {
    INTEGRAL_TECHNIQUE_NONE,
    INTEGRAL_TECHNIQUE_POWER,
    INTEGRAL_TECHNIQUE_EXPONENTIAL,
    INTEGRAL_TECHNIQUE_TRIGONOMETRIC,
    INTEGRAL_TECHNIQUE_SUBSTITUTION,
    INTEGRAL_TECHNIQUE_PARTS,
    INTEGRAL_TECHNIQUE_PARTIAL_FRACTIONS,
    INTEGRAL_TECHNIQUE_OTHER
} IntegralTechnique;

/* Expression parsing */

int parser_parse(Parser *parser, const char *input);

/* Numerical evaluation */

ParserStatus parser_evaluate(
    const Parser *parser,
    int root,
    double x,
    double *result
);

/* Symbolic differentiation */

int parser_differentiate(
    Parser *parser,
    int root
);

/* Symbolic integration */

int parser_integrate(
    Parser *parser,
    int root,
    IntegralWorking *working
);

/* Definite integration */

int parser_integrate_definite(
    Parser *parser,
    int root,
    double lower,
    double upper,
    IntegralWorking *working,
    double *result
);

/* Convert an expression tree into readable text */

int parser_format(
    const Parser *parser,
    int root,
    char *buffer,
    size_t buffer_size
);

#endif
