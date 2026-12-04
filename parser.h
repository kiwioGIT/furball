#ifndef FURBALL_PARSER
#define FURBALL_PARSER

#include "lexer.h"

#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <limits.h>

typedef enum {
    AST_ERROR,
    AST_PROGRAM,
    AST_FUNCTION_DECL,
    AST_FUNCTION_DECL_PARAM_PACK,
    AST_IF_STATEMENT,
    AST_BLOCK,
    AST_BINARY_OP,
    AST_PARAM,
    AST_IDENTIFIER,
    AST_LITERAL,
    AST_FUNCTION_CALL,
    AST_FUNCTION_CALL_PARAM_PACK,
    AST_VALUE_ASSIGN,
    AST_VAR_DECL,
    AST_UNARY_OP,
    AST_TYPE_WORD,

    ast_node_type_count
} astree_node_type_t;

static const short type_to_node_count[ast_node_type_count] = {
    [AST_PROGRAM] = 0,
    [AST_FUNCTION_DECL] = 4,
    [AST_FUNCTION_DECL_PARAM_PACK] = 0,
    [AST_IF_STATEMENT] = 3,
    [AST_BLOCK] = 0,
    [AST_BINARY_OP] = 2,
    [AST_PARAM] = 2,
    [AST_IDENTIFIER] = 0,
    [AST_LITERAL] = 0,
    [AST_FUNCTION_CALL] = 2,
    [AST_FUNCTION_CALL_PARAM_PACK] = 0,
    [AST_VALUE_ASSIGN] = 2,
    [AST_VAR_DECL] = 3,
    [AST_UNARY_OP] = 1,
    [AST_TYPE_WORD] = 0
};

typedef enum {
    UN_LOGICAL_NEGATION,
    UN_VALUE_NEGATION,
    UN_BRACKETS
} unary_op_type;

typedef enum {
    OP_ADD,
    OP_SUB,
    OP_MUL,
    OP_DIV,
    OP_LOGICAL_OR,
    OP_LOGICAL_AND,
    OP_BIGGER,
    OP_SMALLER,
    OP_SMALLER_EQUAL,
    OP_BIGGER_EQUAL,
    OP_EQUAL,
    OP_NOT_EQUAL
} bin_op_type_t;

typedef enum {
    LIT_INT,
    LIT_FLOAT,
    LIT_STRING,
    LIT_CHAR
} literal_type_t;

static const bin_op_type_t bin_op_token_to_node[token_type_count] = {
    [TK_ADD] = OP_ADD,
    [TK_SUB] = OP_SUB,
    [TK_MUL] = OP_MUL,
    [TK_DIV] = OP_DIV,
    [TK_LOGICAL_OR] = OP_LOGICAL_OR,
    [TK_LOGICAL_AND] = OP_LOGICAL_AND,
    [TK_BIGGER] = OP_BIGGER,
    [TK_SMALLER] = OP_SMALLER,
    [TK_SMALLER_EQUAL] = OP_SMALLER_EQUAL,
    [TK_BIGGER_EQUAL] = OP_BIGGER_EQUAL,
    [TK_EQUALITY] = OP_EQUAL,
    [TK_INEQUALITY] = OP_NOT_EQUAL
};



typedef struct string_value {
    char* data;
    int length;
} string_value_t;

typedef struct {
    unary_op_type unary_type;
} astree_node_unary_t;

typedef struct {
    bin_op_type_t op;
} astree_node_binary_op_t;

typedef struct {
    bool has_else;
} astree_node_if_statement_t;

typedef struct {
    char name[32];
} astree_node_identifier_t;

typedef struct {
    char name[32];
} astree_node_function_call_t;

typedef struct {
    type_word_type_t type;
} astree_node_type_word_t;


typedef union literal_type {
    int int_value;
    float float_value;
    char char_value;
    dyn_string_t string_value;
} literal_value_t;

typedef struct {
    literal_type_t literal_type;
    type_word_type_t type_word;
    literal_value_t literal_value;
} astree_node_literal_t;


typedef struct astree_node {

    union {
        astree_node_binary_op_t binary_op;
        astree_node_if_statement_t if_statement;
        astree_node_identifier_t id;
        astree_node_literal_t lit;
        astree_node_unary_t unary;
        astree_node_function_call_t func_call;
        astree_node_type_word_t type_word;
    } node_type_specific;

    astree_node_type_t type;

    struct astree_node** nodes;
    size_t node_count;
    size_t nodes_allocated;

    text_location_t text_location;

} astree_node_t;


astree_node_t* parse_program(token_page_t page, size_t* pos);


#define AST_BINARY_OP_CHILD_LEFT 0
#define AST_BINARY_OP_CHILD_RIGHT 1

#define AST_PARAM_CHILD_TYPE_WORD 0
#define AST_PARAM_CHILD_ID 1

#define AST_VAR_DECL_CHILD_TYPE 0
#define AST_VAR_DECL_CHILD_ID 1
#define AST_VAR_DECL_CHILD_EXPRESSION 2

#define AST_VALUE_ASSIGN_CHILD_ID 0
#define AST_VALUE_ASSIGN_CHILD_EXPRESSION 1

#define AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION 0
#define AST_IF_STATEMENT_CHILD_STATEMENT 1
#define AST_IF_STATEMENT_CHILD_ELSE_STATEMENT 2

#define AST_FUNCTION_DECL_CHILD_ID 0
#define AST_FUNCTION_DECL_CHILD_PARAM_PACK 1
#define AST_FUNCTION_DECL_CHILD_TYPE_WORD 2
#define AST_FUNCTION_DECL_CHILD_STATEMENT 3


#endif