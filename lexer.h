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

    token_type_count
} token_type;




typedef struct dyn_string {
    char* data;
    int size;
} dyn_string_t;

typedef union {
    long long i;
    float f;
    char c;
    dyn_string_t s; 
} token_value_type;

typedef struct token {
    token_type type;
    token_value_type value;
} token_t;

typedef struct token_page {
    token_t* tokens;
    int size;
} token_page_t;


typedef struct state_info {
    bool token_started;
    bool token_ended;
} state_info_t;



static const char atomic_chars[] = {
    '(', ')', '{', '}', ';', ','
};


static char operator_chars[] = {
    '+', '-', '*', '/', '!', '=', '<', '>', '|', '&'
};


dyn_string_t dyn_str_from_view(char* view_start, size_t view_len){
    dyn_string_t d_str = {.data = NULL, .size = view_len};
    d_str.data = (char*)malloc(view_len + 1);
    memcpy(d_str.data, view_start, view_len);
    d_str.data[view_len] = 0;
    
    return d_str;
}

static bool is_digit(char ch){
    return ch >= '0' && ch <= '9';
}

static bool is_name_start(char ch){
    return (ch >= 'A' && ch <= 'Z') ||
           (ch >= 'a' && ch <= 'z') ||
           ch == '_';
}

static bool is_name_char(char ch){
    return is_name_start(ch) || is_digit(ch);
}

static bool is_operator(char ch){
    for (int i = 0; i < sizeof(operator_chars); ++i){
        if (ch == operator_chars[i]){
            return true;
        }
    }

    return false;
}

static bool is_atomic(char ch){
    for (int i = 0; i < sizeof(atomic_chars); ++i){
        if (ch == atomic_chars[i]){
            return true;
        }
    }

    return false;
}


bool is_universal_ender(char ch){
    if (isspace((unsigned char)ch)){ return true; }

    for (int i = 0; i < sizeof(atomic_chars); ++i){
        if (ch == atomic_chars[i]){
            return true;
        }
    }

    return false;
}


bool is_name_ender(char ch){
    if (ch == '\0'){ return true; }

    if (is_universal_ender(ch)){ return true; }

    for (int i = 0; i < sizeof(operator_chars); ++i){
        if (ch == operator_chars[i]){
            return true;
        }
    }

    return false;
}




/**
 * String view to string compare
 */
bool svtoscmp(char* str, char* str_end, char* str2){
    size_t l = strlen(str2);
    if (str_end - str != l){
        return false;
    }
    else return memcmp(str, str2, l) == 0;
}

token_t name_to_token(char* str, char* str_end){
    if (svtoscmp(str, str_end, "if")){
        return (token_t) {.type = TK_IF_WORD};
    }
    if (svtoscmp(str, str_end, "else")){
        return (token_t) {.type = TK_ELSE_WORD};
    }
    if (svtoscmp(str, str_end, "while")){
        return (token_t) {.type = TK_WHILE_WORD};
    }
    if (svtoscmp(str, str_end, "for")){
        return (token_t) {.type = TK_FOR_WORD};
    }
    if (svtoscmp(str, str_end, "int")){
        return (token_t) {.type = TK_TYPE_WORD};
    }
    if (svtoscmp(str, str_end, "fn")){
        return (token_t) {.type = TK_FUNCTION_WORD};
    }

    for (size_t i = 0; i < str_end - str; ++i){
        if (!is_name_char(str[i])){
            return (token_t) {.type = TK_ERROR};
        }
    }

    token_t tk;
    tk.type = TK_IDENTIFIER;
    tk.value.s = dyn_str_from_view(str, str_end - str);
    return tk;
}

token_t op_to_token(char* str, char* str_end){
    token_t tk = {.type = TK_ERROR};

    if (svtoscmp(str, str_end, "+")){
        tk.type = TK_ADD;
    }
    else if (svtoscmp(str, str_end, "-")){
        tk.type = TK_SUB;
    }
    else if (svtoscmp(str, str_end, "*")){
        tk.type = TK_MUL;
    }
    else if (svtoscmp(str, str_end, "/")){
        tk.type = TK_DIV;
    }
    else if (svtoscmp(str, str_end, "!")){
        tk.type = TK_LOGICAL_NEGATION;
    }
    else if (svtoscmp(str, str_end, "<")){
        tk.type = TK_SMALLER;
    }
    else if (svtoscmp(str, str_end, ">")){
        tk.type = TK_BIGGER;
    }
    else if (svtoscmp(str, str_end, "=")){
        tk.type = TK_VALUE_ASSIGN;
    }
    else if (svtoscmp(str, str_end, "==")){
        tk.type = TK_EQUALITY;
    }
    else if (svtoscmp(str, str_end, "!=")){
        tk.type = TK_INEQUALITY;
    }
    else if (svtoscmp(str, str_end, ">=")){
        tk.type = TK_BIGGER_EQUAL;
    }
    else if (svtoscmp(str, str_end, "<=")){
        tk.type = TK_SMALLER_EQUAL;
    }
    else if (svtoscmp(str, str_end, "||")){
        tk.type = TK_LOGICAL_OR;
    }
    else if (svtoscmp(str, str_end, "&&")){
        tk.type = TK_LOGICAL_AND;
    }
    else if (svtoscmp(str, str_end, "->")){
        tk.type = TK_TRAIL_RETURN;
    }


    return tk;
}


void add_token_to_page(token_page_t* page, token_t tk){
    page->tokens[page->size++] = tk;
}



bool try_read_scalar_literal(char** i_str, token_page_t* page){
    if (!is_digit(*(*i_str))){ return false;}

    char* str_start = *i_str;
    bool is_decimal = false;
    while (!is_name_ender(**i_str)) {
        if (**i_str == '.') {
            is_decimal = true;
        }
        ++(*i_str);
    }

    char* str_end = *i_str;

    if (is_decimal){
        float value = strtof(str_start, &str_end);

        // Error
        if (str_end == str_start){
            add_token_to_page(page, (token_t){.type = TK_ERROR});

            return true;
        }
        token_t new_token;
        new_token.type = TK_FLOAT_LITERAL;
        new_token.value.f = value;

        add_token_to_page(page, new_token);
        return true;
    }
    else {
        long value = strtol(str_start, &str_end, 10);

        // Error
        if (str_end == str_start){
            add_token_to_page(page, (token_t){.type = TK_ERROR});

            return true;
        }
        token_t new_token;
        new_token.type = TK_INT_LITERAL;
        new_token.value.i = value;

        add_token_to_page(page, new_token);
        return true;
        }
}

bool try_read_char_literal(char** i_str, token_page_t* page){
    if (**i_str != '\''){ return false;}

    ++(*i_str);
    char* str_start = *i_str;
    
    while (**i_str != '\'') {++(*i_str); }

    char* str_end = *i_str;
    ++(*i_str);

    if (str_end - str_start == 1){
        add_token_to_page(page, (token_t){.type = TK_CHAR_LITERAL, .value = str_start[0]});
    }
    else {
        add_token_to_page(page, (token_t){.type = TK_ERROR, .value = 0});
    }
    return true;
}

bool try_read_string_literal(char** i_str, token_page_t* page){
    if (**i_str != '"'){ return false;}

    ++(*i_str);
    char* str_start = *i_str;

    while (**i_str != '"') {++(*i_str); }

    char* str_end = *i_str;
    ++(*i_str);

    token_t new_token;
    new_token.type = TK_STRING_LITERAL;
    new_token.value.s = dyn_str_from_view(str_start, str_end - str_start);
    add_token_to_page(page, new_token);
    return true;
}

bool try_read_name(char** i_str, token_page_t* page){
    if (!is_name_start(**i_str)){ return false; }

    char* str_start = *i_str;

    while (!is_name_ender(**i_str)) { ++(*i_str); }
    
    add_token_to_page(page, name_to_token(str_start, *i_str));
    return true;
}


bool try_read_operator(char** i_str, token_page_t* page){
    if (!is_operator(**i_str)){ return false;}

    char* str_start = *i_str;

    while (is_operator(**i_str)) {++(*i_str);}

    add_token_to_page(page, op_to_token(str_start, *i_str));
    return true;
}

bool try_read_atomic(char** i_str, token_page_t* page){
    if (!is_atomic(**i_str)){ return false;}
    token_t tk = {.type = TK_ERROR};
    if (**i_str == '('){
        tk.type = TK_BRACKET_OPEN;
    }
    else if (**i_str == ')'){
        tk.type = TK_BRACKET_CLOSE;
    }
    else if (**i_str == '{'){
        tk.type = TK_BLOCK_OPEN;
    }
    else if (**i_str == '}'){
        tk.type = TK_BLOCK_CLOSE;
    }
    else if (**i_str == ';'){
        tk.type = TK_STATEMENT_END;
    }
    else if (**i_str == ','){
        tk.type = TK_COMMA;
    }
    else {
        return false;
    }

    ++(*i_str);
    add_token_to_page(page, tk);

    return true;
}

token_page_t tokenize(char* i_str){

    token_page_t page = {.tokens = (token_t*)malloc(sizeof(token_t) * 1000), .size = 0};

    while(*i_str){
        while (isspace((unsigned char)(*i_str))){ ++i_str; } // Skips WhiteSpace

        if (!*i_str){return page;}
        
        if      (try_read_atomic        (&i_str, &page));
        else if (try_read_scalar_literal   (&i_str, &page));
        else if (try_read_name          (&i_str, &page));
        else if (try_read_operator      (&i_str, &page));
        else if (try_read_char_literal  (&i_str, &page));
        else if (try_read_string_literal(&i_str, &page));
        else {
            printf("uknown token start: %c\n", *i_str);
            ++i_str;
        }

    }

    return page;
}

void print_token(token_t tk){
    switch (tk.type)
    {
    case TK_ERROR:
        printf("ERR_INVALID_STRING->%s, first char: %i", tk.value.s, tk.value.s.data[0]);
        break;
    case TK_INT_LITERAL:
        printf("INT_LITERAL-%i", tk.value.i);
        break;
    case TK_STRING_LITERAL:
        printf("STRING_LITERAL-%s", tk.value.s.data);
        break;
    case TK_CHAR_LITERAL:
        printf("CHAR_LITERAL-%c", tk.value.c);
        break;
    case TK_IDENTIFIER:
        printf("ID-%s", tk.value.s.data);
        break;
    case TK_MUL:
        printf("MULL");
        break;
    case TK_ADD:
        printf("ADD");
        break;
    case TK_SUB:
        printf("SUB");
        break;
    case TK_DIV:
        printf("DIV");
        break;
    case TK_BRACKET_OPEN:
        printf("(");
        break;
    case TK_BRACKET_CLOSE:
        printf(")");
        break;
    case TK_BLOCK_OPEN:
        printf("{");
        break;
    case TK_BLOCK_CLOSE:
        printf("}");
        break;
    case TK_STATEMENT_END:
        printf(";");
        break;
    case TK_IF_WORD:
        printf("IF_WORD");
        break;
    case TK_ELSE_WORD:
        printf("ELSE_WORD");
        break;
    case TK_WHILE_WORD:
        printf("WHILE_WORD");
        break;
    case TK_FOR_WORD:
        printf("FOR_WORD");
        break;
    case TK_VAR_DECLARATION:
        printf("VAR_DECL");
        break;
    case TK_VALUE_ASSIGN:
        printf("VAL_ASSIGN");
        break;
    case TK_TYPE_WORD:
        printf("TYPE_WORD");
        break;
    case TK_BLOCK:
        printf("BLOCK");
        break;
    case TK_BRACKETS:
        printf("BRACKETS");
        break;
    case TK_VALUE_NEGATION:
        printf("VALUE_NEG");
        break;
    case TK_LOGICAL_NEGATION:
        printf("LOGICAL_NEG");
        break;
    case TK_LOGICAL_AND:
        printf("LOGICAL_AND");
        break;
    case TK_LOGICAL_OR:
        printf("LOGICAL_OR");
        break;
    case TK_IF_ELSE_WORD:
        printf("IF_ELSE");
        break;
    case TK_EQUALITY:
        printf("EQUALITY");
        break;
    case TK_BIGGER:
        printf("BIGGER");
        break;
    case TK_SMALLER:
        printf("SMALLER");
        break;
    case TK_SMALLER_EQUAL:
        printf("SMALLER_EQUAL");
        break;
    case TK_BIGGER_EQUAL:
        printf("BIGGER_EQUAL");
        break;
    case TK_FUNCTION_WORD:
        printf("FUNCTION");
        break;
    case TK_PARAMETER_PACK:
        printf("PARAMETER_PACK");
        break;
    case TK_PARAMETER:
        printf("PARAMETER");
        break;
    case TK_FUNCTION_CALL:
        printf("FUNCTION_CALL");
        break;
    case TK_FUNCTION_CALL_PACK:
        printf("FUNCTION_CALL_PACK");
        break;
    case TK_PROGRAM:
        printf("PROGRAM");
        break;
    default:
        printf("UNKNOWN_TOKEN-%i", tk.type);
        break;
    }
}

void print_out_token_page(token_page_t page){
    for (int i = 0; i < page.size; ++i){
        print_token(page.tokens[i]);
        printf("\n");
    }
}

#endif