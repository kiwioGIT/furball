#include "lexer.h"
#include "textout.h"
#include <unistd.h>


typedef struct {
    char *name;
    token_t token;
} keyword_entry_t;

typedef struct {
    char *symbol;
    token_type_t type;
} operator_entry_t;

typedef struct {
    char symbol;
    token_type_t type;
} atomic_token_entry_t;

static const keyword_entry_t keywords_tokens[] = {
    { "if",       { .type = TK_IF_WORD } },
    { "else",     { .type = TK_ELSE_WORD } },
    { "while",    { .type = TK_WHILE_WORD } },
    { "for",      { .type = TK_FOR_WORD } },
    { "fn",       { .type = TK_FUNCTION_WORD } },
    { "return",   { .type = TK_RETURN_WORD } },
    
    { "as",       { .type = TK_AS_WORD } },

    { "i64",      { .type = TK_TYPE_WORD, .value = { .type_word = T_I64 } } },
    { "i32",      { .type = TK_TYPE_WORD, .value = { .type_word = T_I32 } } },
    { "i16",      { .type = TK_TYPE_WORD, .value = { .type_word = T_I16 } } },
    { "i8",       { .type = TK_TYPE_WORD, .value = { .type_word = T_I8 } } },

    { "u64",      { .type = TK_TYPE_WORD, .value = { .type_word = T_UI64 } } },
    { "u32",      { .type = TK_TYPE_WORD, .value = { .type_word = T_UI32 } } },
    { "u16",      { .type = TK_TYPE_WORD, .value = { .type_word = T_UI16 } } },
    { "u8",       { .type = TK_TYPE_WORD, .value = { .type_word = T_UI8 } } },

    { "f32",      { .type = TK_TYPE_WORD, .value = { .type_word = T_F32 } } },
    { "f64",      { .type = TK_TYPE_WORD, .value = { .type_word = T_F64 } } },
    { "char",     { .type = TK_TYPE_WORD, .value = { .type_word = T_CHAR } } },
    { "bool",     { .type = TK_TYPE_WORD, .value = { .type_word = T_BOOL } } },
    { "void",     { .type = TK_TYPE_WORD, .value = { .type_word = T_VOID } } },

    { "cvariadic",{ .type = TK_TYPE_WORD, .value = { .type_word = T_CVARIADIC}}},

    { "break",    { .type = TK_BREAK_WORD}},
    { "continue", { .type = TK_CONTINUE_WORD}},

    { "mut",      { .type = TK_MUT_WORD}},
    { "const",    { .type = TK_CONST_WORD}},


    { "external", { .type = TK_EXTERNAL_WORD, .value = { .type_word = T_CHAR } } },
};

#define KEYWORDS_COUNT (sizeof(keywords_tokens) / sizeof(keywords_tokens[0]))

#define OPERATOR_LIST \
    X("+",  TK_ADD) \
    X("-",  TK_SUB) \
    X("*",  TK_MUL) \
    X("/",  TK_DIV) \
    X("!",  TK_LOGICAL_NEGATION) \
    X("<",  TK_SMALLER) \
    X(">",  TK_BIGGER) \
    X("=",  TK_VALUE_ASSIGN) \
    X("==", TK_EQUALITY) \
    X("!=", TK_INEQUALITY) \
    X(">=", TK_BIGGER_EQUAL) \
    X("<=", TK_SMALLER_EQUAL) \
    X("||", TK_LOGICAL_OR) \
    X("&&", TK_LOGICAL_AND) \
    X("->", TK_ARROW)


#define X(symbol, type) { symbol, type },
static const operator_entry_t operators_tokens[] = {
    OPERATOR_LIST
};
#undef X

#define OPERATORS_COUNT (sizeof(operators_tokens) / sizeof(operators_tokens[0]))

#define X(symbol, type) symbol[0],
static const char operator_first_chars[] = {
    OPERATOR_LIST
};
#undef X
#undef OPERATOR_LIST

#define OPERATOR_FIRST_CHARS_COUNT (sizeof(operator_first_chars) / sizeof(operator_first_chars[0]))

#define ATOMICS_LIST \
    X('(', TK_BRACKET_OPEN) \
    X(')', TK_BRACKET_CLOSE) \
    X('{', TK_BLOCK_OPEN) \
    X('}', TK_BLOCK_CLOSE) \
    X(';', TK_STATEMENT_END) \
    X(',', TK_COMMA) \
    X('[', TK_SQUARE_OPEN) \
    X(']', TK_SQUARE_CLOSE)

#define X(symbol, type) {symbol, type},
static const atomic_token_entry_t atomic_chars_tokens[] = {
    ATOMICS_LIST
};
#undef X

#define ATOMICS_COUNT (sizeof(atomic_chars_tokens) / sizeof(atomic_chars_tokens[0]))

#define X(symbol, type) symbol,
static const char atomic_first_chars[] = {
    ATOMICS_LIST
};
#undef X
#undef ATOMICS_LIST





void gen_list_free(gen_list_t* list){
    if (list == NULL){return;}
    gen_list_t* next = list->next;
    free(list);
    gen_list_free(next);
}

void gen_list_free_payloads(gen_list_t* list){
    while (list != NULL){
        free(list->payload);
        list = list->next;
    }
}

gen_list_t* gen_list_create(){
    gen_list_t* list = (gen_list_t*)malloc(sizeof(gen_list_t));
    list->next = NULL;
    list->payload = NULL;
    return list;
}

void gen_list_append(gen_list_t* list, void* load){
    while (list->next != NULL){
        list = list->next;
    }
    list->next = gen_list_create();
    list->next->payload = load;
}

char* absolute_path(const char *path) {
    if (path[0] == '/') {
        return strdup(path);
    }

    char *cwd = getcwd(NULL, 0);
    if (!cwd) return NULL;

    size_t size = strlen(cwd) + strlen(path) + 2;
    char *result = malloc(size);

    if (result) {
        snprintf(result, size, "%s/%s", cwd, path);
    }

    free(cwd);
    return result;
}

dyn_string_t dyn_str_from_view(char* view_start, size_t view_len){
    dyn_string_t d_str = {.data = NULL, .size = view_len};
    d_str.data = (char*)malloc(view_len + 1);
    memcpy(d_str.data, view_start, view_len);
    d_str.data[view_len] = 0;
    
    return d_str;
}

dyn_string_t dyn_str_duplicate(dyn_string_t d_s){
    dyn_string_t out = {0};
    out.data = (char*)malloc(d_s.size + 1);
    out.size = d_s.size;
    strcpy(out.data, d_s.data);
    out.data[d_s.size] = 0;
    return out;
}

void dyn_str_d_free(dyn_string_t d_s){
    free(d_s.data);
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

static bool is_operator_char(char c) {
    for (size_t i = 0; i < OPERATORS_COUNT; i++) {
        for (size_t j = 0; operators_tokens[i].symbol[j] != '\0'; j++) {
            if (operators_tokens[i].symbol[j] == c) {
                return true;
            }
        }
    }

    return false;
}


bool is_universal_ender(char ch){
    if (isspace((unsigned char)ch)){ return true; }

    for (int i = 0; i < sizeof(atomic_first_chars); ++i){
        if (ch == atomic_first_chars[i]){
            return true;
        }
    }

    return false;
}


bool is_name_ender(char ch){
    if (ch == '\0'){ return true; }

    if (is_universal_ender(ch)){ return true; }

    for (int i = 0; i < sizeof(operator_first_chars); ++i){
        if (ch == operator_first_chars[i]){
            return true;
        }
    }

    return false;
}


bool svtoscmp(char* str, char* str_end, char* str2){
    size_t l = strlen(str2);
    if (str_end - str != l){
        return false;
    }
    else return memcmp(str, str2, l) == 0;
}

bool keyword_lookup(char* str, char* str_end, token_t* out) {
    for (size_t i = 0; i < KEYWORDS_COUNT; i++) {
        if (svtoscmp(str, str_end, keywords_tokens[i].name)) {
            *out = keywords_tokens[i].token;
            return true;
        }
    }

    return false;
}

bool operator_look_up(char* str, char* str_end, token_t* out){
    for (size_t i = 0; i < OPERATORS_COUNT; i++) {
        if (svtoscmp(str, str_end, operators_tokens[i].symbol)) {
            out->type = operators_tokens[i].type;
            return true;
        }
    }

    return false;
}

token_t name_to_token(char* str, char* str_end){
    token_t tk = {.type = TK_ERROR, .text_location = {0}, .value = {0}};

    if (keyword_lookup(str, str_end, &tk)) {
        return tk;
    }

    for (size_t i = 0; i < str_end - str; ++i){
        if (!is_name_char(str[i])){
            return (token_t) {.type = TK_ERROR};
        }
    }

    tk.type = TK_IDENTIFIER;
    tk.value.s = dyn_str_from_view(str, str_end - str);
    return tk;
}

token_type_t op_to_token_type(char* str, char* str_end){
    for (size_t i = 0; i < OPERATORS_COUNT; i++) {
        if (svtoscmp(str, str_end, operators_tokens[i].symbol)) {
            return operators_tokens[i].type;
        }
    }

    return TK_ERROR;
}


void add_token_to_page(token_page_t* page, token_t tk){
    if (page->size >= page->capacity){
        page->capacity = page->capacity == 0 ? 1000 : page->capacity * 2;
        page->tokens = (token_t*)realloc(page->tokens, sizeof(token_t) * page->capacity);
    }
    page->tokens[page->size++] = tk;
}


bool try_read_scalar_literal(char** i_str, token_page_t* page, token_t* return_token){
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
            *return_token = (token_t){.type = TK_ERROR};

            return true;
        }
        token_t new_token;
        new_token.type = TK_FLOAT_LITERAL;
        new_token.value.f = value;

        *return_token = new_token;
        return true;
    }
    else {
        long value = strtol(str_start, &str_end, 10);

        // Error
        if (str_end == str_start){
            *return_token = (token_t){.type = TK_ERROR};

            return true;
        }
        token_t new_token;
        new_token.type = TK_INT_LITERAL;
        new_token.value.i = value;

        *return_token = new_token;
        return true;
        }
}

static bool decode_escape_char(char escaped, char* out){
    switch (escaped){
    case 'n':  *out = '\n'; return true;
    case 't':  *out = '\t'; return true;
    case 'r':  *out = '\r'; return true;
    case 'a':  *out = '\a'; return true;
    case 'b':  *out = '\b'; return true;
    case 'f':  *out = '\f'; return true;
    case 'v':  *out = '\v'; return true;
    case '\\': *out = '\\'; return true;
    case '\'': *out = '\''; return true;
    case '"':  *out = '"';  return true;
    case '?':  *out = '?';  return true;
    case '0':  *out = '\0'; return true;
    default:
        return false;
    }
}

bool try_read_char_literal(char** i_str, token_page_t* page, token_t* return_token){
    if (**i_str != '\''){ return false;}

    ++(*i_str);
    char* str_start = *i_str;
    
    while (**i_str && **i_str != '\'' && **i_str != '\n') {
        if (**i_str == '\\'){
            ++(*i_str);
            if (!**i_str || **i_str == '\n'){ break; }
        }
        ++(*i_str);
    }

    if (**i_str != '\''){
        *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        return true;
    }

    char* str_end = *i_str;
    ++(*i_str);

    if (str_end - str_start == 1){
        *return_token = (token_t){.type = TK_CHAR_LITERAL, .value = {.c = str_start[0]}};
    }
    else if (str_end - str_start == 2 && str_start[0] == '\\'){
        char escaped = 0;
        if (decode_escape_char(str_start[1], &escaped)){
            *return_token = (token_t){.type = TK_CHAR_LITERAL, .value = {.c = escaped}};
        }
        else{
            *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        }
    }
    else{
        *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
    }
    return true;
}

bool try_read_string_literal(char** i_str, token_page_t* page, token_t* return_token){
    if (**i_str != '"'){ return false;}

    ++(*i_str);
    char* str_start = *i_str;

    while (**i_str && **i_str != '"' && **i_str != '\n'){
        if (**i_str == '\\'){
            ++(*i_str);
            if (!**i_str || **i_str == '\n'){ break; }
        }
        ++(*i_str);
    }

    if (**i_str != '"'){
        *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        return true;
    }

    char* str_end = *i_str;
    ++(*i_str);

    size_t raw_len = (size_t)(str_end - str_start);
    char* decoded = (char*)malloc(raw_len + 1);
    if (decoded == NULL){
        *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        return true;
    }

    size_t out_len = 0;
    bool valid = true;
    for (char* p = str_start; p < str_end; ){
        if (*p == '\\'){
            if (p + 1 >= str_end){
                valid = false;
                break;
            }
            char escaped = 0;
            if (!decode_escape_char(p[1], &escaped)){
                valid = false;
                break;
            }
            decoded[out_len++] = escaped;
            p += 2;
        }
        else{
            decoded[out_len++] = *p;
            ++p;
        }
    }

    if (!valid){
        free(decoded);
        *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        return true;
    }

    decoded[out_len] = '\0';

    token_t new_token;
    new_token.type = TK_STRING_LITERAL;
    new_token.value.s.data = decoded;
    new_token.value.s.size = (int)out_len;
    *return_token = new_token;
    return true;
}

bool try_read_name(char** i_str, token_page_t* page, token_t* return_token){
    if (!is_name_start(**i_str)){ return false; }

    char* str_start = *i_str;

    while (!is_name_ender(**i_str)) { ++(*i_str); }
    
    *return_token = name_to_token(str_start, *i_str);
    return true;
}


bool try_read_operator(char** i_str, token_page_t* page, token_t* return_token){
    if (!is_operator_char(**i_str)){ return false;}

    char* str_start = *i_str;

    token_t ret_tk;
    char* last_valid_end = *i_str;
    
    while (is_operator_char(**i_str)) {
        ++(*i_str);
        if(operator_look_up(str_start, *i_str, &ret_tk)){
            *return_token = ret_tk;
            last_valid_end = *i_str;
        }
        
    }
    
    *i_str = last_valid_end;
    
    return last_valid_end != str_start;
}

bool atomic_token_lookup(char c, token_t *out) {
    for (size_t i = 0; i < ATOMICS_COUNT; i++) {
        if (c == atomic_chars_tokens[i].symbol) {
            out->type = atomic_chars_tokens[i].type;
            return true;
        }
    }

    return false;
}

bool try_read_atomic(char** i_str, token_page_t* page, token_t* return_token){
    token_t tk = {.type = TK_ERROR};
    if (!atomic_token_lookup(**i_str, &tk)) {
        return false;
    }

    ++(*i_str);
    *return_token = tk;

    return true;
}

token_page_t tokenize(char* filepath){


    FILE *file = fopen(filepath, "r");

    if (file == NULL) {
        perror(filepath);
        return (token_page_t){.size = 0, .tokens = NULL};;
    }

    fseek(file, 0, SEEK_END);

    long size = ftell(file);
    rewind(file);
    char* text = malloc(size + 1);

    if (text == NULL) {
        fclose(file);
        return (token_page_t){.size = 0, .tokens = NULL};
    }
    size_t bytes_read = fread(text, 1, (size_t)size, file);
    text[bytes_read] = '\0';

    char* page_text_start = text;

    token_page_t page = {.tokens = (token_t*)malloc(sizeof(token_t) * 1000), .size = 0, .capacity = 1000};
    char* i_str = page_text_start;
    size_t nl_count = 2;
    char* last_nl = page_text_start - 1;


    text_location_t last_unknown_start_error = {.line_num = 0, .in_line_pos = 0, .length = 0, .origin_filepath = filepath};

    while(*i_str){
        while (isspace((unsigned char)(*i_str))){// Skips WhiteSpace
            if (*i_str == '\n'){
                if (last_unknown_start_error.length != 0){
                    print_located_error_msg(last_unknown_start_error, ERROR_HEADLINE, "Unknown token start: %c", *(i_str - last_unknown_start_error.length));
                    last_unknown_start_error.length = 0;
                }
                ++nl_count;
                last_nl = i_str;
            }
            ++i_str; 
        } 

        if (!*i_str){break;}

        if (i_str[0] == '/' && i_str[1] == '/'){
            if (last_unknown_start_error.length != 0){
                print_located_error_msg(last_unknown_start_error, ERROR_HEADLINE, "Unknown token start: %c", *(i_str - last_unknown_start_error.length));
                last_unknown_start_error.length = 0;
            }
            while (*i_str && *i_str != '\n'){ ++i_str; }
            continue;
        }

        if (i_str[0] == '/' && i_str[1] == '*'){
            if (last_unknown_start_error.length != 0){
                print_located_error_msg(last_unknown_start_error, ERROR_HEADLINE, "Unknown token start: %c", *(i_str - last_unknown_start_error.length));
                last_unknown_start_error.length = 0;
            }
            i_str += 2;
            while (*i_str && !(i_str[0] == '*' && i_str[1] == '/')){
                if (*i_str == '\n'){
                    ++nl_count;
                    last_nl = i_str;
                }
                ++i_str;
            }
            if (*i_str){
                i_str += 2;
            }
            continue;
        }

        char* token_text_start = i_str;
        token_t new_token = (token_t){.type = TK_ERROR};
        if      (try_read_atomic        (&i_str, &page, &new_token));
        else if (try_read_scalar_literal(&i_str, &page, &new_token));
        else if (try_read_name          (&i_str, &page, &new_token));
        else if (try_read_operator      (&i_str, &page, &new_token));
        else if (try_read_char_literal  (&i_str, &page, &new_token));
        else if (try_read_string_literal(&i_str, &page, &new_token));
        else {
            if (last_unknown_start_error.length == 0){
                last_unknown_start_error = (text_location_t){.line_num = nl_count - 1, .in_line_pos = token_text_start - last_nl - 1, .length = 1, .origin_filepath = filepath};
            }
            else{
                last_unknown_start_error.length++;
            }
            ++i_str;
            continue;
        }
        if (last_unknown_start_error.length != 0){
            print_located_error_msg(last_unknown_start_error, ERROR_HEADLINE, "Unknown token start: %c", *(last_nl + last_unknown_start_error.length));
            last_unknown_start_error.length = 0;
        }
        new_token.text_location.line_num = nl_count - 1;
        new_token.text_location.in_line_pos = token_text_start - last_nl - 1;
        new_token.text_location.length = i_str - token_text_start;
        new_token.text_location.origin_filepath = filepath;//absolute_path(filepath);
        
        //if (new_token.type == TK_INT_LITERAL){
        //   printf("%lli\n", new_token.value.i);
        //}
        add_token_to_page(&page, new_token);
    }

    add_token_to_page(&page, (token_t){.type = TK_END_OF_FILE, .text_location = (text_location_t){.in_line_pos = 0, .line_num = nl_count - 1, .origin_filepath = filepath, .length = 0}});

    free(text);
    fclose(file);

    return page;
}

