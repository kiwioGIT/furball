#include "textout.h"

const char t_word_str_name[][_TYPE_WORD_COUNT] = {
    [T_ERROR]       = "ERROR_t",
    [T_UNKNOWN_NUMERIC]     = "UNKNOWN_NUMERIC_t",

    [T_VOID]        = "void",

    [T_CHAR]        = "char",

    [T_I8]          = "i8",
    [T_I16]         = "i16",
    [T_I32]         = "i32",
    [T_I64]         = "i64",    
    
    [T_F32]         = "f32",
    [T_F64]         = "f64",

    [T_UI8]          = "u8",
    [T_UI16]         = "u16",
    [T_UI32]         = "u32",
    [T_UI64]         = "u64",    
    
    [T_BOOL]        = "bool",

    [T_PTR]         = "ptr",

    [T_ARRAY]       = "ARRAY",

    [T_FUNCTION]    = "fn",
};

const char *node_type_str_names[AST_NODE_TYPE_COUNT] = {
    [AST_ERROR]                    = "AST_ERROR",
    [AST_PROGRAM]                  = "AST_PROGRAM",
    [AST_FUNCTION_DECL]            = "AST_FUNCTION_DECL",
    [AST_FUNCTION_DECL_PARAM_PACK] = "AST_FUNCTION_DECL_PARAM_PACK",
    [AST_IF_STATEMENT]             = "AST_IF_STATEMENT",
    [AST_BLOCK]                    = "AST_BLOCK",
    [AST_BINARY_OP]                = "AST_BINARY_OP",
    [AST_PARAM]                    = "AST_PARAM",
    [AST_IDENTIFIER]               = "AST_IDENTIFIER",
    [AST_LITERAL]                  = "AST_LITERAL",
    [AST_FUNCTION_CALL]            = "AST_FUNCTION_CALL",
    [AST_FUNCTION_CALL_PARAM_PACK] = "AST_FUNCTION_CALL_PARAM_PACK",
    [AST_VALUE_ASSIGN]             = "AST_VALUE_ASSIGN",
    [AST_VAR_DECL]                 = "AST_VAR_DECL",
    [AST_UNARY_OP]                 = "AST_UNARY_OP",
    [AST_WHILE_STATEMENT]          = "AST_WHILE_STATEMENT",
    [AST_RETURN_STATEMENT]         = "AST_RETURN_STATEMENT",
    [AST_AS_NODE]                  = "AST_AS_NODE"
};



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


bool print_located_error_msg(text_location_t location, const char* headline, const char* format, ...){
    
    FILE *file = fopen(location.origin_filepath, "r");

    if (file == NULL) {
        printf("Error printing: File unavaible: ");
        perror(location.origin_filepath);
        printf("Original headline: %s\n", headline);
        va_list args;
        va_start(args, format);
        printf("Original message: ");
        vprintf(format, args);
        va_end(args);
        printf("\n");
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
        }
        if (nl_count == location.line_num){
            ++i_str;
            break;
        }
        ++i_str;
    }
    if (!*i_str){
        perror("\033[1;31mERROR\033[0m - text location non-existant\n");
        free(text);
        fclose(file);
        return false;
    }
    
    char line_num_str[30] = { 0 };
    sprintf(line_num_str, "%zu", nl_count);
    int line_num_str_len = strlen(line_num_str);
    printf("%s:%s:%zu: %s\n", location.origin_filepath, line_num_str, location.in_line_pos, headline);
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
    printf("\033[33m");
    for (int i = 0; i < location.length; ++i) { putchar('^'); }
    printf("\033[0m");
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
            printf("LITERAL_INT->%lli", node->node_type_specific.lit.literal_value.int_value);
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
    case AST_BLOCK:
        printf("BLOCK");
        break;
    case AST_UNARY_OP:
        printf("UNARY->ID: %i", node->node_type_specific.unary.unary_type);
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
    case AST_RETURN_STATEMENT:
        printf("RETURN_STATEMENT");
        break;
    case AST_AS_NODE:
        printf("AS_NODE");
        break;
    case AST_TYPE:
        printf("TYPE->WORD_ID->%i", node->node_type_specific.type_node.type.word);
        break;
    default:
        printf("UNNAMED_NODE->%i", node->type);
        break;
    }
    printf(node->result_expression_type.word ? " ~ %s" : "",  t_word_str_name[node->result_expression_type.word]);
    if (node->result_expression_type.word == T_PTR || node->result_expression_type.word == T_ARRAY){
        printf("-> %s", t_word_str_name[node->result_expression_type.ptr_target->word]);
    }

}

st_string_t token_to_str(token_t tk){
    st_string_t str = {.data = 0};
    switch (tk.type)
    {
    case TK_ERROR:
        sprintf(str.data, "TK_ERR");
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
        sprintf(str.data, "*");
        break;
    case TK_ADD:
        sprintf(str.data, "+");
        break;
    case TK_SUB:
        sprintf(str.data, "-");
        break;
    case TK_DIV:
        sprintf(str.data, "/");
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
    case TK_VALUE_ASSIGN:
        sprintf(str.data, "VAL_ASSIGN");
        break;
    case TK_TYPE_WORD:
        sprintf(str.data, "TYPE_WORD");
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
    case TK_END_OF_FILE:
        sprintf(str.data, "END_OF_FILE");
        break;
    default:
        sprintf(str.data, "UNKNOWN_TOKEN-%i", tk.type);
        break;
    }
    return str;
}

void print_token(token_t tk){
    printf("%s", token_to_str(tk).data);
}

void print_out_token_page(token_page_t page){
    for (int i = 0; i < page.size; ++i){
        print_token(page.tokens[i]);
        printf("\n");
    }
}
