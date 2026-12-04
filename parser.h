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


void print_token(token_t tk);
bool print_located_error_msg(text_location_t location, const char* format, ...);
//st_string_t token_to_str(token_t tk);

static astree_node_t** node_new_extra_child(astree_node_t * parrent){
    if (parrent->node_count >= parrent->nodes_allocated){
        astree_node_t** new_data = (astree_node_t**)malloc((parrent->nodes_allocated *  2 + 1) * sizeof(astree_node_t*));
        astree_node_t** old_data = (astree_node_t**)parrent->nodes;
        for (size_t i = 0; i < parrent->node_count; ++i){
            new_data[i] = old_data[i];
        }
        free(parrent->nodes);
        parrent->nodes = new_data;
        parrent->nodes_allocated = 2 * parrent->nodes_allocated + 1;
    }
    ++parrent->node_count;
    return (astree_node_t**)(parrent->nodes + parrent->node_count - 1) ;
}


astree_node_t* create_node(astree_node_type_t type, text_location_t location){
    astree_node_t* node = (astree_node_t*)malloc(sizeof(astree_node_t));

    node->node_count = type_to_node_count[type];
    node->text_location = location;
    node->nodes = NULL;
    if (node->node_count > 0){
        node->nodes = (astree_node_t**)malloc(sizeof(astree_node_t*) * node->node_count);
    }
    node->nodes_allocated = node->node_count;

    node->type = type;
    return node;
}

astree_node_t* node_from_id_token(token_t id_tk){
    astree_node_t* node = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(node->node_type_specific.id.name, id_tk.value.s.data);
    return node;
}


astree_node_t* create_literal(literal_type_t lit_type, void* value, text_location_t location){
    astree_node_t* node = create_node(AST_LITERAL, location);
    node->node_type_specific.lit.literal_type = lit_type;
    switch (lit_type)
    {
    case LIT_INT:
        node->node_type_specific.lit.literal_value.int_value = *(int*)value;
        node->node_type_specific.lit.type_word = TWORD_I32;
        break;
    case LIT_CHAR:
        node->node_type_specific.lit.literal_value.char_value = *(char*)value;
        node->node_type_specific.lit.type_word = TWORD_CHAR;
        break;
    case LIT_FLOAT:
        node->node_type_specific.lit.literal_value.float_value = *(float*)value;
        node->node_type_specific.lit.type_word = TWORD_F32;
        break;
    case LIT_STRING:
        node->node_type_specific.lit.literal_value.string_value = *(dyn_string_t*)value;
        node->node_type_specific.lit.type_word = TWORD_CHAR;
        break;
    default:
        break;
    }
    return node;
}

astree_node_t* parse_expression(token_page_t page, size_t* pos);

astree_node_t* parse_statement(token_page_t page, size_t* pos);

token_t parse_eat(token_page_t page, size_t* pos, token_type tk_type){
    if (tk_type == TK_NO_TOKEN){
        return (token_t){.type = TK_NO_TOKEN};
    }

    if (tk_type == page.tokens[*pos].type){
        
        //printf("eaten: ");
        //print_token(page.tokens[*pos]);
        //printf("\n");
        
        *pos += 1;
        return page.tokens[*pos - 1];
    }
    else{
        //print_located_error_msg(page.tokens[*pos].text_location, "Unexpected token: %s", token_to_str(page.tokens[*pos]));
        printf("parsing error:\n");
        printf("    line: %lli, position: %lli\n", page.tokens[*pos].text_location.line_num, page.tokens[*pos].text_location.in_line_pos);
        printf("    recived: ");
        print_token((token_t){.type = tk_type, .value = { .i = 0}});
        printf("\n    expected: ");
        print_token(page.tokens[*pos]);
        printf("\n");
        return (token_t) {.type = TK_ERROR};
    }
}

bool token_type_belongs_to(token_type tk_type, const token_type accepting[], size_t count){
    for (size_t i = 0; i < count; ++i){
        if (accepting[i] == tk_type){
            return true;
        }
    }
    return false;
}



astree_node_t* parse_pack_like(token_page_t page, size_t* pos, token_type open_type, token_type close_type, token_type separator_type, astree_node_type_t result_type,
                                astree_node_t* (*inner_parser)(token_page_t, size_t*), const token_type inner_types[], size_t inner_types_count){
    
    
    token_t open_tk = parse_eat(page, pos, open_type);
    astree_node_t* block = create_node(result_type, open_tk.text_location);

    //size_t i = 0;
    while (token_type_belongs_to(page.tokens[*pos].type, inner_types, inner_types_count)){
        //block->nodes[i] = inner_parser(page, pos);
        //i++;

        *node_new_extra_child(block) = inner_parser(page, pos);

        if (!(page.tokens[*pos].type == close_type)) {
            parse_eat(page, pos, separator_type);
        }
    }
    parse_eat(page, pos, close_type);
    //block->node_count = i;
    return block;
}

#define AST_BINARY_OP_CHILD_LEFT 0
#define AST_BINARY_OP_CHILD_RIGHT 1

astree_node_t* parse_binary_stacking_operation(token_page_t page, size_t* pos, token_type* accepting_tokens, size_t accepting_token_count,
                                              astree_node_t* (*next_parse_level)(token_page_t, size_t*)){

    astree_node_t* left = next_parse_level(page, pos);
    
    
    while (token_type_belongs_to(page.tokens[*pos].type, accepting_tokens, accepting_token_count)){
        
        astree_node_t* new_node = create_node(AST_BINARY_OP, left->text_location);
        new_node->nodes[AST_BINARY_OP_CHILD_LEFT] = left;
        
        new_node->type = AST_BINARY_OP;
        new_node->node_type_specific.binary_op.op = bin_op_token_to_node[page.tokens[*pos].type];
        
        parse_eat(page, pos, page.tokens[*pos].type);

        new_node->nodes[AST_BINARY_OP_CHILD_RIGHT] = next_parse_level(page, pos);
        left = new_node;
        
    }

    return left;
}

static const token_type expression_first[] = {
    TK_IDENTIFIER,
    TK_INT_LITERAL,
    TK_SUB,
    TK_LOGICAL_NEGATION,
    TK_CHAR_LITERAL,
    TK_STRING_LITERAL
}; 

astree_node_t* parse_function_call_pack(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BRACKET_OPEN, TK_BRACKET_CLOSE, TK_COMMA, AST_FUNCTION_CALL_PARAM_PACK,
                            parse_expression, expression_first, sizeof(expression_first));
}

astree_node_t* parse_primary(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_IDENTIFIER){
        token_t tk = parse_eat(page, pos, TK_IDENTIFIER);
        if (page.tokens[*pos].type == TK_BRACKET_OPEN){
            astree_node_t* node = create_node(AST_FUNCTION_CALL, tk.text_location);
            strcpy(node->node_type_specific.func_call.name, tk.value.s.data);
            node->nodes[0] = parse_function_call_pack(page, pos);
            return node;
        }
        else {
            astree_node_t* node = create_node(AST_IDENTIFIER, tk.text_location);
            strcpy(node->node_type_specific.id.name, tk.value.s.data);
            return node;
        }
    }
    if (page.tokens[*pos].type == TK_INT_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_INT_LITERAL);
        astree_node_t* node = create_literal(LIT_INT, &page.tokens[*pos].value.i, lit_tk.text_location);
        
        return node;
    }
    if (page.tokens[*pos].type == TK_CHAR_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_CHAR_LITERAL);
        astree_node_t* node = create_literal(LIT_CHAR, &page.tokens[*pos].value.c, lit_tk.text_location);
        
        return node;
    }
    if (page.tokens[*pos].type == TK_FLOAT_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_FLOAT_LITERAL);
        astree_node_t* node = create_literal(LIT_FLOAT, &page.tokens[*pos].value.f, lit_tk.text_location);
        
        return node;
    }
    if (page.tokens[*pos].type == TK_STRING_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_STRING_LITERAL);
        astree_node_t* node = create_literal(LIT_STRING, &page.tokens[*pos].value.s, lit_tk.text_location);
        
        return node;
    }
    if (page.tokens[*pos].type == TK_BRACKET_OPEN) {
        token_t open_tk = parse_eat(page, pos, TK_BRACKET_OPEN);
        astree_node_t* node = create_node(AST_UNARY_OP, open_tk.text_location);
        node->node_type_specific.unary.unary_type = UN_BRACKETS;
        
        node->nodes[0] = parse_expression(page, pos);
        parse_eat(page, pos, TK_BRACKET_CLOSE);
        node->node_count = 1;
        return node;
    }

    return NULL;
}

astree_node_t* parse_factor(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_SUB){

        token_t subtk = parse_eat(page, pos, TK_SUB);

        astree_node_t* node = create_node(AST_UNARY_OP, subtk.text_location);
        node->node_type_specific.unary.unary_type = UN_VALUE_NEGATION;
        
        
        node->nodes[0] = parse_primary(page, pos);

        return node;
    }
    if (page.tokens[*pos].type == TK_LOGICAL_NEGATION){
        token_t neg_tk = parse_eat(page, pos, TK_LOGICAL_NEGATION);
        astree_node_t* node = create_node(AST_UNARY_OP, neg_tk.text_location);
        node->node_type_specific.unary.unary_type = UN_LOGICAL_NEGATION;
        
        
        node->nodes[0] = parse_primary(page, pos);

        return node;
    }

    return parse_primary(page, pos);

}

astree_node_t* parse_term(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_MUL, TK_DIV}, 2, parse_factor);
}

astree_node_t* parse_arithmetic_expression(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_ADD, TK_SUB}, 2, parse_term);
}

astree_node_t* parse_comparison(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_BIGGER, TK_BIGGER_EQUAL, TK_SMALLER, TK_SMALLER_EQUAL}, 4, parse_arithmetic_expression);
}

astree_node_t* parse_equality(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_EQUALITY, TK_INEQUALITY}, 2, parse_comparison);
}

astree_node_t* parse_logical_and(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_LOGICAL_AND}, 1, parse_equality);
}

astree_node_t* parse_logical_or(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TK_LOGICAL_OR}, 1, parse_logical_and);
}

astree_node_t* parse_expression(token_page_t page, size_t* pos){
    return parse_logical_or(page, pos);
}



bool is_first_S(token_type t){
    return t == TK_TYPE_WORD || t == TK_BLOCK_OPEN || t == TK_IF_WORD || t == TK_IDENTIFIER;
}

#define AST_PARAM_CHILD_TYPE_WORD 0
#define AST_PARAM_CHILD_ID 1

astree_node_t* parse_parameter(token_page_t page, size_t* pos){

    token_t type_tk = parse_eat(page, pos, TK_TYPE_WORD);

    astree_node_t* node = create_node(AST_PARAM, type_tk.text_location);

    
    token_t id_tk =  parse_eat(page, pos, TK_IDENTIFIER);

    node->nodes[AST_PARAM_CHILD_TYPE_WORD] = create_node(AST_TYPE_WORD, type_tk.text_location);
    node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_word.type = type_tk.value.type_word;
    node->nodes[AST_PARAM_CHILD_ID] = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name, id_tk.value.s.data);
    
    return node;
}


astree_node_t* parse_Block(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BLOCK_OPEN, TK_BLOCK_CLOSE, TK_NO_TOKEN, AST_BLOCK,
        parse_statement, (token_type[]){TK_TYPE_WORD, TK_BLOCK_OPEN, TK_IF_WORD, TK_IDENTIFIER}, 4);
}


astree_node_t* parse_param_pack(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BRACKET_OPEN, TK_BRACKET_CLOSE, TK_COMMA, AST_FUNCTION_DECL_PARAM_PACK,
        parse_parameter, (token_type[]){TK_TYPE_WORD}, 1);
}

#define AST_VAR_DECL_CHILD_TYPE 0
#define AST_VAR_DECL_CHILD_ID 1
#define AST_VAR_DECL_CHILD_EXPRESSION 2

astree_node_t* parse_var_declaration(token_page_t page, size_t* pos){

    token_t type_tk = parse_eat(page, pos, TK_TYPE_WORD);

    astree_node_t* v = create_node(AST_VAR_DECL, type_tk.text_location);
    

    v->nodes[0] = create_node(AST_TYPE_WORD, type_tk.text_location);
    v->nodes[0]->node_type_specific.type_word.type = type_tk.value.type_word;

    token_t id_tk = parse_eat(page, pos, TK_IDENTIFIER);

    v->nodes[1] = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(v->nodes[1]->node_type_specific.id.name, id_tk.value.s.data);

    parse_eat(page, pos, TK_VALUE_ASSIGN);
    v->nodes[2] = parse_expression(page, pos);
    parse_eat(page, pos, TK_STATEMENT_END);

    return v;
}

#define AST_VALUE_ASSIGN_CHILD_ID 0
#define AST_VALUE_ASSIGN_CHILD_EXPRESSION 1

astree_node_t* parse_assign_or_call(token_page_t page, size_t* pos){

    token_t id_tk = parse_eat(page, pos, TK_IDENTIFIER);

    
    if (page.tokens[*pos].type == TK_BRACKET_OPEN){
        astree_node_t* v = create_node(AST_FUNCTION_CALL, id_tk.text_location);
        v->nodes[0] = create_node(AST_IDENTIFIER, id_tk.text_location);
        strcpy(v->nodes[0]->node_type_specific.id.name, id_tk.value.s.data);
        v->nodes[1] = parse_function_call_pack(page, pos);
        parse_eat(page, pos, TK_STATEMENT_END);
        return v;
    }
    else {
        astree_node_t* v = create_node(AST_VALUE_ASSIGN, id_tk.text_location);

        v->nodes[0] = node_from_id_token(id_tk);

        parse_eat(page, pos, TK_VALUE_ASSIGN);
        v->nodes[1] = parse_expression(page, pos);
        parse_eat(page, pos, TK_STATEMENT_END);
        return v;
    }
}

#define AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION 0
#define AST_IF_STATEMENT_CHILD_STATEMENT 1
#define AST_IF_STATEMENT_CHILD_ELSE_STATEMENT 2

astree_node_t* parse_if_statement(token_page_t page, size_t* pos){

    token_t if_tk = parse_eat(page, pos, TK_IF_WORD);

    astree_node_t* if_node = create_node(AST_IF_STATEMENT, if_tk.text_location);

    
    parse_eat(page, pos, TK_BRACKET_OPEN);

    if_node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION] = parse_expression(page, pos);

    parse_eat(page, pos, TK_BRACKET_CLOSE);

    if_node->nodes[AST_IF_STATEMENT_CHILD_STATEMENT] = parse_statement(page, pos);
    if_node->node_type_specific.if_statement.has_else = false;

    if_node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT] = create_node(AST_BLOCK, if_tk.text_location);

    if (page.tokens[*pos].type == TK_ELSE_WORD){
        parse_eat(page, pos, TK_ELSE_WORD);
        if_node->node_type_specific.if_statement.has_else = true;
        if_node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT] = parse_statement(page,pos);
    }

    return if_node;
}

astree_node_t* parse_statement(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_BLOCK_OPEN){
        return parse_Block(page, pos);
    }
    else if (page.tokens[*pos].type == TK_TYPE_WORD){
        return parse_var_declaration(page,pos);
    }
    else if (page.tokens[*pos].type == TK_IF_WORD){
        return parse_if_statement(page, pos);
    }
    else if (page.tokens[*pos].type == TK_IDENTIFIER){
        return parse_assign_or_call(page, pos);
    }

    return NULL;
}

#define AST_FUNCTION_DECL_CHILD_ID 0
#define AST_FUNCTION_DECL_CHILD_PARAM_PACK 1
#define AST_FUNCTION_DECL_CHILD_TYPE_WORD 2
#define AST_FUNCTION_DECL_CHILD_STATEMENT 3

astree_node_t* parse_function(token_page_t page, size_t* pos){
    token_t fn_tk = parse_eat(page, pos, TK_FUNCTION_WORD);

    astree_node_t* node = create_node(AST_FUNCTION_DECL, fn_tk.text_location);
    


    node->nodes[AST_FUNCTION_DECL_CHILD_ID] = node_from_id_token(parse_eat(page, pos, TK_IDENTIFIER));
    
    node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK] = parse_param_pack(page, pos);

    parse_eat(page, pos, TK_TRAIL_RETURN);

    token_t type_tk = parse_eat(page, pos, TK_TYPE_WORD);
    node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD] = create_node(AST_TYPE_WORD, type_tk.text_location);
    node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]->node_type_specific.type_word.type = type_tk.value.type_word;

    node->nodes[AST_FUNCTION_DECL_CHILD_STATEMENT] = parse_statement(page, pos);

    node->node_count = 4;

    return node;
}

astree_node_t* parse_top_level(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_TYPE_WORD){
        return parse_var_declaration(page, pos);
    }
    if (page.tokens[*pos].type == TK_FUNCTION_WORD){
        return parse_function(page, pos);
    }
    return NULL;
}

astree_node_t* parse_program(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_NO_TOKEN, TK_NO_TOKEN, TK_NO_TOKEN, AST_PROGRAM,
                            parse_top_level, (token_type[]){TK_FUNCTION_WORD, TK_TYPE_WORD}, 2);
}



#include "textout.h"
#endif