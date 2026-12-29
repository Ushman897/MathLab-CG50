
#ifndef MATHLAB_PARSER_H
#define MATHLAB_PARSER_H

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

int parser_parse(Parser *parser, const char *input);

ParserStatus parser_evaluate(
    const Parser *parser,
    int root,
    double x,
    double *result
);

#endif
