#ifndef FURBALL_LEXER
#define FURBALL_LEXER



#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <ctype.h>

typedef enum {
    TK_ERROR,

    TK_INT_LITERAL,
    TK_FLOAT_LITERAL,
    TK_CHAR_LITERAL,
    TK_STRING_LITERAL,

    TK_ADD,
    TK_SUB,
    TK_MUL,
    TK_DIV,

    TK_EQUALITY,
    TK_BIGGER,
    TK_SMALLER,
    TK_SMALLER_EQUAL,
    TK_BIGGER_EQUAL,

    TK_INEQUALITY,

    TK_LOGICAL_OR,
    TK_LOGICAL_AND,

    TK_ARITHMETIC_EXPRESSION,
    TK_EXPRESSION,

    TK_IDENTIFIER,

    TK_NO_TOKEN,

    TK_VAR_DECLARATION,

    TK_BRACKET_OPEN,
    TK_BRACKET_CLOSE,

    TK_BLOCK_OPEN,
    TK_BLOCK_CLOSE,

    TK_STATEMENT_END,

    TK_IF_WORD,
    TK_ELSE_WORD,
    TK_WHILE_WORD,
    TK_FOR_WORD,

    TK_TYPE_WORD,

    TK_VALUE_ASSIGN,

    TK_BLOCK,
    TK_BRACKETS,
    TK_LOGICAL_NEGATION,
    TK_VALUE_NEGATION,
    TK_IF_ELSE_WORD,
    TK_COMMA,
    TK_FUNCTION_WORD,

    TK_PARAMETER_PACK,
    TK_TRAIL_RETURN,
    TK_PARAMETER,
    TK_PROGRAM,
    TK_FUNCTION_CALL,
    TK_FUNCTION_CALL_PACK,

    TK_END_OF_FILE,

    token_type_count
} token_type;


typedef enum type_word_type {
    TWORD_ERROR,
    TWORD_I64,
    TWORD_I32,
    TWORD_I16,
    TWORD_I8,
    TWORD_CHAR,
    TWORD_F32
} type_word_type_t;

typedef struct dyn_string {
    char* data;
    int size;
} dyn_string_t;

typedef union {
    long long i;
    float f;
    char c;
    dyn_string_t s;
    type_word_type_t type_word;
} token_value_type;

typedef struct {
    size_t line_num;
    size_t in_line_pos;
    size_t length;
    char* origin_filepath;
} text_location_t;

typedef struct token {
    token_type type;
    token_value_type value;
    text_location_t text_location;
} token_t;

typedef struct token_page {
    token_t* tokens;
    int size;
} token_page_t;


typedef struct state_info {
    bool token_started;
    bool token_ended;
} state_info_t;


token_page_t tokenize(char* filepath);

#endif