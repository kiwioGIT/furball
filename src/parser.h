#ifndef FURBALL_PARSER
#define FURBALL_PARSER


#include "lexer.h"
#include "hashmap.h"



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

    //AST_TYPE_WORD,

    AST_WHILE_STATEMENT,
    AST_FOR_STATEMENT,
    AST_RETURN_STATEMENT,

    AST_ARRAY_LOOKUP,

    AST_TYPE,

    AST_ARRAY_VALUE_BLOCK,

    AST_AS_NODE,
    AST_BREAK_NODE,
    AST_CONTINUE_NODE,

    AST_NODE_TYPE_COUNT
} astree_node_type_t;

#define EXPRESSION_NODES {AST_BINARY_OP, AST_IDENTIFIER, AST_LITERAL, AST_FUNCTION_CALL, AST_UNARY_OP}

static const short type_to_node_count[AST_NODE_TYPE_COUNT] = {
    [AST_ERROR] = 0,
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
    [AST_TYPE] = 0,
    [AST_WHILE_STATEMENT] = 2,
    [AST_RETURN_STATEMENT] = 1,
    [AST_AS_NODE] = 2,
    [AST_BREAK_NODE] = 0,
    [AST_CONTINUE_NODE] = 0,
    [AST_ARRAY_LOOKUP] = 2,
    [AST_ARRAY_VALUE_BLOCK] = 0,
};

_Static_assert(sizeof(type_to_node_count) / sizeof(type_to_node_count[0]) == AST_NODE_TYPE_COUNT, "type_to_node_count lookup table has incorrect size");

typedef enum {
    UN_LOGICAL_NEGATION,
    UN_VALUE_NEGATION,
    UN_BRACKETS,
    UN_ADDRESS_OF,
    UN_DEREFERNECE,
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
    OP_NOT_EQUAL,

    OP_COUNT
} bin_op_type_t;

typedef enum {
    LIT_ERR,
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
    type_t type;
} astree_node_type_node_t;

typedef struct {
    bool is_external;
    bool is_forward_declare;
    bool is_cvariadic;
} astree_node_type_function_decl_t;

typedef union literal_value {
    long long int int_value;
    float float_value;
    char char_value;
    dyn_string_t string_value;
} literal_value_t;

typedef struct {
    literal_type_t literal_type;
    type_word_type_t type_word;
    literal_value_t literal_value;
} astree_node_literal_t;

typedef struct {
    ex_str_t unique_name;
} astree_node_loop_t;

typedef struct {
} astree_node_as_t;

typedef struct {
    ex_str_t loop_unique_name;
} astree_node_break_t;

typedef struct {
    ex_str_t loop_unique_name;
} astree_node_continue_t;


typedef struct map_list map_list_t;

typedef union {
    astree_node_binary_op_t binary_op;
    astree_node_if_statement_t if_statement;
    astree_node_identifier_t id;
    astree_node_literal_t lit;
    astree_node_unary_t unary;
    astree_node_function_call_t func_call;
    astree_node_type_function_decl_t func_decl;
    astree_node_as_t as_word;
    astree_node_loop_t loop;
    astree_node_continue_t continue_node;
    astree_node_break_t break_node;
    astree_node_type_node_t type_node;
} node_specifics_t;

typedef struct astree_node {

    node_specifics_t node_type_specific;

    astree_node_type_t type;

    struct astree_node** nodes;

    struct astree_node* parrent;

    map_list_t* map_list;

    size_t node_count;
    size_t nodes_allocated;

    type_t result_expression_type;

    text_location_t text_location;

    bool is_l_side;

} astree_node_t;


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
#define AST_IF_STATEMENT_CHILD_BODY_STATEMENT 1
#define AST_IF_STATEMENT_CHILD_ELSE_STATEMENT 2

#define AST_FUNCTION_DECL_CHILD_ID 0
#define AST_FUNCTION_DECL_CHILD_PARAM_PACK 1
#define AST_FUNCTION_DECL_CHILD_TYPE_WORD 2
#define AST_FUNCTION_DECL_CHILD_BODY_STATEMENT 3

#define AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION 0
#define AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT 1

#define AST_FUNCTION_CALL_CHILD_ID 0
#define AST_FUNCTION_CALL_CHILD_PARAM_PACK 1

#define AST_RETURN_STATEMENT_CHILD_EXPR 0

#define AST_AS_NODE_CHILD_INNER_PRIMARY 0
#define AST_AS_NODE_CHILD_RESULT_TYPE 1

#define AST_ARRAY_LOOKUP_CHILD_PRIMARY 0
#define AST_ARRAY_LOOKUP_CHILD_IDX 1

astree_node_t* create_node(astree_node_type_t type, text_location_t location);
astree_node_t* parse_page(token_page_t page);
void free_astree(astree_node_t* node);


static const token_type_t EXPRESSION_FIRST[] = {
    TK_IDENTIFIER,
    TK_INT_LITERAL,
    TK_SUB,
    TK_LOGICAL_NEGATION,
    TK_CHAR_LITERAL,
    TK_STRING_LITERAL,
    TK_ARROW,
    TK_BRACKET_OPEN,
    TK_SQUARE_OPEN,
}; 

#define EXPRESSION_FIRST_COUNT sizeof(EXPRESSION_FIRST) / sizeof(EXPRESSION_FIRST[0])

static const token_type_t STATEMENT_FIRST[] = {
    TK_IDENTIFIER,
    TK_TYPE_WORD,
    TK_BLOCK_OPEN,
    TK_IF_WORD,
    TK_WHILE_WORD,
    TK_FOR_WORD,
    TK_RETURN_WORD,
    TK_EXTERNAL_WORD,
    TK_BREAK_WORD,
    TK_CONTINUE_WORD,
    TK_MUT_WORD,
    TK_CONST_WORD,
    TK_ARROW,
    TK_BRACKET_OPEN,
};

static const token_type_t TYPE_FIRST[] = {
    TK_TYPE_WORD,
    TK_MUT_WORD,
    TK_MUL,
    TK_ARROW,
};

#define TYPE_FIST_COUNT sizeof(TYPE_FIRST) / sizeof(TYPE_FIRST[0])


#endif
