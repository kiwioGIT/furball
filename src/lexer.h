#ifndef FURBALL_LEXER
#define FURBALL_LEXER

#include "general.h"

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

    TK_IDENTIFIER,

    TK_NO_TOKEN,

    TK_BRACKET_OPEN,
    TK_BRACKET_CLOSE,

    TK_BLOCK_OPEN,
    TK_BLOCK_CLOSE,

    TK_SQUARE_OPEN,
    TK_SQUARE_CLOSE,

    TK_STATEMENT_END,

    TK_IF_WORD,
    TK_ELSE_WORD,
    TK_WHILE_WORD,
    TK_FOR_WORD,

    TK_TYPE_WORD,

    TK_EXTERNAL_WORD,

    TK_VALUE_ASSIGN,

    TK_LOGICAL_NEGATION,
    

    TK_COMMA,
    TK_FUNCTION_WORD,

    TK_ARROW,

    TK_RETURN_WORD,

    TK_BREAK_WORD,
    TK_CONTINUE_WORD,

    TK_AS_WORD,

    TK_MUT_WORD,

    TK_END_OF_FILE,

    TK_CONST_WORD,

    TK_CVARIADIC_WORD,

    token_type_count
} token_type_t;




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
    token_type_t type;
    token_value_type value;
    text_location_t text_location;
} token_t;

typedef struct token_page {
    token_t* tokens;
    int size;
    int capacity;
} token_page_t;


typedef struct state_info {
    bool token_started;
    bool token_ended;
} state_info_t;


typedef struct hashMap hashmap_t;


typedef struct map_list {
    hashmap_t* map;
    struct map_list* next;
} map_list_t;


typedef struct gen_list{
    struct gen_list* next;
    void* payload;
} gen_list_t;


dyn_string_t dyn_str_duplicate(dyn_string_t d_s);
void dyn_str_d_free(dyn_string_t d_s);
void gen_list_free(gen_list_t* list);

void gen_list_free_payloads(gen_list_t* list);
gen_list_t* gen_list_create();
void gen_list_append(gen_list_t* list, void* load);

token_page_t tokenize(char* filepath);

#endif