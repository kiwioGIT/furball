#include "lexer.h"
#include "textout.h"
#include <unistd.h>

static const char atomic_chars[] = {
    '(', ')', '{', '}', ';', ','
};


static char operator_chars[] = {
    '+', '-', '*', '/', '!', '=', '<', '>', '|', '&'
};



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
    if (svtoscmp(str, str_end, "fn")){
        return (token_t) {.type = TK_FUNCTION_WORD};
    }
    if (svtoscmp(str, str_end, "return")){
        return (token_t) {.type = TK_RETURN_WORD};
    }
    if (svtoscmp(str, str_end, "i64")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_I64}};
    }
    if (svtoscmp(str, str_end, "i32")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_I32}};
    }
    if (svtoscmp(str, str_end, "i16")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_I16}};
    }
    if (svtoscmp(str, str_end, "i8")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_I8}};
    }
    if (svtoscmp(str, str_end, "f32")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_F32}};
    }
    if (svtoscmp(str, str_end, "char")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_CHAR}};
    }
    if (svtoscmp(str, str_end, "void")){
        return (token_t) {.type = TK_TYPE_WORD, .value = { .type_word = T_VOID}};
    }
    if (svtoscmp(str, str_end, "external")){
        return (token_t) {.type = TK_EXTERNAL_WORD, .value = { .type_word = T_CHAR}};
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

bool try_read_char_literal(char** i_str, token_page_t* page, token_t* return_token){
    if (**i_str != '\''){ return false;}

    ++(*i_str);
    char* str_start = *i_str;
    
    while (**i_str != '\'') {++(*i_str); }

    char* str_end = *i_str;
    ++(*i_str);

    if (str_end - str_start == 1){
        *return_token = (token_t){.type = TK_CHAR_LITERAL, .value = {.c = str_start[0]}};
    }
    else {
        if (str_start[0] == '\\' && str_start[1] == 'n'){
            *return_token = (token_t){.type = TK_CHAR_LITERAL, .value = {.c = '\n'}};
        }
        else{
            *return_token = (token_t){.type = TK_ERROR, .value = { .i = 0}};
        }
    }
    return true;
}

bool try_read_string_literal(char** i_str, token_page_t* page, token_t* return_token){
    if (**i_str != '"'){ return false;}

    ++(*i_str);
    char* str_start = *i_str;

    while (**i_str != '"') {++(*i_str); }

    char* str_end = *i_str;
    ++(*i_str);

    token_t new_token;
    new_token.type = TK_STRING_LITERAL;
    new_token.value.s = dyn_str_from_view(str_start, str_end - str_start);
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
    if (!is_operator(**i_str)){ return false;}

    char* str_start = *i_str;

    while (is_operator(**i_str)) {++(*i_str);}

    *return_token = op_to_token(str_start, *i_str);
    return true;
}

bool try_read_atomic(char** i_str, token_page_t* page, token_t* return_token){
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

    token_page_t page = {.tokens = (token_t*)malloc(sizeof(token_t) * 1000), .size = 0};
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

