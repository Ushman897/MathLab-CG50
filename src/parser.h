
#ifndef MATHLAB_PARSER_H
#define MATHLAB_PARSER_H

#include <stddef.h>

#define PARSER_MAX_NODES 96
#define PARSER_MAX_DEPTH 32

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

/* Convert an expression tree into readable text */
int parser_format(
    const Parser *parser,
    int root,
    char *buffer,
    size_t buffer_size
);

#endif
