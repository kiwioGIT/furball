#ifndef FURBALL_TEXTOUT
#define FURBALL_TEXTOUT

#include "lexer.h"
#include "parser.h"

void print_node(astree_node_t* node);
void print_op_type(bin_op_type_t op);

typedef struct st_string {
    char data[40];
} st_string_t;

void print_out_tree_impl(astree_node_t* tree, char* pref, int pref_end){
    printf("%s", pref);
    printf("-----> ");
    print_node(tree);
    putchar('\n');

    char new_pref[50];

    memcpy(new_pref, pref, 50);

    new_pref[pref_end++] = '\t';
    new_pref[pref_end++] = '|';

    char new_pref2[50];

    memcpy(new_pref2, new_pref, 50);
    new_pref2[pref_end - 1] = ' ';

    for (int i = 0; i < tree->node_count; ++i){
        print_out_tree_impl(tree->nodes[i], i == tree->node_count - 1 ? new_pref2 : new_pref, pref_end);
    }
}

void print_out_tree(astree_node_t* tree){
    char c[1000] = {0};
    print_out_tree_impl(tree, c, 0);
}


bool print_located_error_msg(text_location_t location, const char* format, ...){

    FILE *file = fopen(location.origin_filepath, "r");

    if (file == NULL) {
        perror(location.origin_filepath);
        return 1;
    }

    fseek(file, 0, SEEK_END);

    long size = ftell(file);
    rewind(file);
    char* text = malloc(size + 1);

    if (text == NULL) {
        fclose(file);
        return 1;
    }
    size_t bytes_read = fread(text, 1, (size_t)size, file);
    text[bytes_read] = '\0';

    char* i_str = text;
    size_t nl_count = 1;
    while(*i_str){
        if (*i_str == '\n'){
            ++nl_count;
            ++i_str;
        }
        if (nl_count == location.line_num){
            break;
        }
        ++i_str;
    }
    if (!*i_str){return false;}
    
    char line_num_str[30] = { 0 };
    sprintf(line_num_str, "%lld", nl_count);
    int line_num_str_len = strlen(line_num_str);
    printf("\n");
    printf("from %s:%s:%i: \033[1;31mERROR\033[0m\n", location.origin_filepath, line_num_str, location.in_line_pos);
    for (int i = 0; i < line_num_str_len + 3; ++i) {putchar(' '); }
    printf("|\n ");
    printf(" %s |", line_num_str);

    while(*i_str != '\n' && *i_str != '\0') {
        putchar(*i_str);
        ++i_str;
    }
    putchar('\n');
    for (int i = 0; i < line_num_str_len + 3; ++i) {putchar(' '); }
    printf("|");
    for (int i = 0; i < location.in_line_pos; ++i) {putchar(' '); }
    for (int i = 0; i < location.length; ++i) { putchar('^'); }

    printf(" <-- ");
    va_list args;
    va_start(args, format);

    vprintf(format, args);

    va_end(args);

    putchar('\n');

    free(text);
    fclose(file);
    return true;
}


void print_op_type(bin_op_type_t op){
    switch (op)
    {
    case OP_ADD:
        printf("ADD");
        break;
    case OP_SUB:
        printf("SUB");
        break;
    case OP_MUL:
        printf("MUL");
        break;
    case OP_DIV:
        printf("DIV");
        break;
    case OP_BIGGER:
        printf("BIGGER");
        break;
    case OP_SMALLER:
        printf("SMALLER");
        break;
    case OP_BIGGER_EQUAL:
        printf("BIGGER_EQUAL");
        break;
    case OP_SMALLER_EQUAL:
        printf("SMALLER_EQUAL");
        break;
    case OP_EQUAL:
        printf("EQUAL");
        break;
    case OP_NOT_EQUAL:
        printf("NOT_EQUAL");
        break;
    case OP_LOGICAL_AND:
        printf("AND");
        break;
    case OP_LOGICAL_OR:
        printf("OR");
        break;
    default:
        break;
    }
}


void print_node(astree_node_t* node){
    if (node == NULL){
        printf("NULL");
        return;
    }
    switch (node->type)
    {
    case AST_LITERAL:
        {
        switch (node->node_type_specific.lit.literal_type)
        {
        case LIT_INT:
            printf("LITERAL_INT->%i", node->node_type_specific.lit.literal_value.int_value);
            break;
        case LIT_CHAR:
            printf("LITERAL_CHAR->%c", node->node_type_specific.lit.literal_value.char_value);
            break;
        case LIT_FLOAT:
            printf("LITERAL_FLOAT->%f", node->node_type_specific.lit.literal_value.float_value);
            break;
        case LIT_STRING:
            printf("LITERAL_STRING->%s", node->node_type_specific.lit.literal_value.string_value.data);
            break;
        default:
            break;
        }
        
        break;
        }
    case AST_IDENTIFIER:
        printf("ID->%s", node->node_type_specific.id.name);
        break;
    case AST_BINARY_OP:
        printf("BIN_OP->");
        print_op_type(node->node_type_specific.binary_op.op);
        break;
    case AST_IF_STATEMENT:
        printf("IF_WORD");
        break;
    case AST_VAR_DECL:
        printf("VAR_DECL");
        break;
    case AST_VALUE_ASSIGN:
        printf("VAL_ASSIGN");
        break;
    case AST_TYPE_WORD:
        printf("TYPE_WORD");
        break;
    case AST_BLOCK:
        printf("BLOCK");
        break;
    case AST_UNARY_OP:
        printf("UNARY");
        break;
    case AST_FUNCTION_DECL_PARAM_PACK:
        printf("PARAMETER_PACK");
        break;
    case AST_PARAM:
        printf("PARAMETER");
        break;
    case AST_FUNCTION_CALL:
        printf("FUNCTION_CALL");
        break;
    case AST_FUNCTION_CALL_PARAM_PACK:
        printf("FUNCTION_CALL_PACK");
        break;
    case AST_PROGRAM:
        printf("PROGRAM");
        break;
    case AST_FUNCTION_DECL:
        printf("FUNCTION_DECL");
        break;
    default:
        printf("UNKNOWN_NODE->%i", node->type);
        break;
    }
}

st_string_t token_to_str(token_t tk){
    st_string_t str = {.data = 0};
    switch (tk.type)
    {
    case TK_ERROR:
        sprintf(str.data, "ERR_INVALID_STRING->%s, first char: %i", tk.value.s.data, tk.value.s.data[0]);
        break;
    case TK_INT_LITERAL:
        sprintf(str.data, "INT_LITERAL-%lli", tk.value.i);
        break;
    case TK_STRING_LITERAL:
        sprintf(str.data, "STRING_LITERAL-%s", tk.value.s.data);
        break;
    case TK_CHAR_LITERAL:
        sprintf(str.data, "CHAR_LITERAL-%c", tk.value.c);
        break;
    case TK_IDENTIFIER:
        sprintf(str.data, "ID-%s", tk.value.s.data);
        break;
    case TK_MUL:
        sprintf(str.data, "MULL");
        break;
    case TK_ADD:
        sprintf(str.data, "ADD");
        break;
    case TK_SUB:
        sprintf(str.data, "SUB");
        break;
    case TK_DIV:
        sprintf(str.data, "DIV");
        break;
    case TK_BRACKET_OPEN:
        sprintf(str.data, "(");
        break;
    case TK_BRACKET_CLOSE:
        sprintf(str.data, ")");
        break;
    case TK_BLOCK_OPEN:
        sprintf(str.data, "{");
        break;
    case TK_BLOCK_CLOSE:
        sprintf(str.data, "}");
        break;
    case TK_STATEMENT_END:
        sprintf(str.data, ";");
        break;
    case TK_IF_WORD:
        sprintf(str.data, "IF_WORD");
        break;
    case TK_ELSE_WORD:
        sprintf(str.data, "ELSE_WORD");
        break;
    case TK_WHILE_WORD:
        sprintf(str.data, "WHILE_WORD");
        break;
    case TK_FOR_WORD:
        sprintf(str.data, "FOR_WORD");
        break;
    case TK_VAR_DECLARATION:
        sprintf(str.data, "VAR_DECL");
        break;
    case TK_VALUE_ASSIGN:
        sprintf(str.data, "VAL_ASSIGN");
        break;
    case TK_TYPE_WORD:
        sprintf(str.data, "TYPE_WORD");
        break;
    case TK_BLOCK:
        sprintf(str.data, "BLOCK");
        break;
    case TK_BRACKETS:
        sprintf(str.data, "BRACKETS");
        break;
    case TK_VALUE_NEGATION:
        sprintf(str.data, "VALUE_NEG");
        break;
    case TK_LOGICAL_NEGATION:
        sprintf(str.data, "LOGICAL_NEG");
        break;
    case TK_LOGICAL_AND:
        sprintf(str.data, "LOGICAL_AND");
        break;
    case TK_LOGICAL_OR:
        sprintf(str.data, "LOGICAL_OR");
        break;
    case TK_IF_ELSE_WORD:
        sprintf(str.data, "IF_ELSE");
        break;
    case TK_EQUALITY:
        sprintf(str.data, "EQUALITY");
        break;
    case TK_BIGGER:
        sprintf(str.data, "BIGGER");
        break;
    case TK_SMALLER:
        sprintf(str.data, "SMALLER");
        break;
    case TK_SMALLER_EQUAL:
        sprintf(str.data, "SMALLER_EQUAL");
        break;
    case TK_BIGGER_EQUAL:
        sprintf(str.data, "BIGGER_EQUAL");
        break;
    case TK_FUNCTION_WORD:
        sprintf(str.data, "FUNCTION");
        break;
    case TK_PARAMETER_PACK:
        sprintf(str.data, "PARAMETER_PACK");
        break;
    case TK_PARAMETER:
        sprintf(str.data, "PARAMETER");
        break;
    case TK_FUNCTION_CALL:
        sprintf(str.data, "FUNCTION_CALL");
        break;
    case TK_FUNCTION_CALL_PACK:
        sprintf(str.data, "FUNCTION_CALL_PACK");
        break;
    case TK_PROGRAM:
        sprintf(str.data, "PROGRAM");
        break;
    default:
        sprintf(str.data, "UNKNOWN_TOKEN-%i", tk.type);
        break;
    }
}

void print_token(token_t tk){
    printf("%s", token_to_str(tk));
}

void print_out_token_page(token_page_t page){
    for (int i = 0; i < page.size; ++i){
        print_token(page.tokens[i]);
        printf("\n");
    }
}

#endif