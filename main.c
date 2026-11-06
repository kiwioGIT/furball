#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>



#include "lexer.h"


typedef struct ptree_node {
    token_t token;
    struct ptree_node* nodes[5];
    int node_count;
} ptree_node_t;

ptree_node_t* parse_expression(token_page_t page, size_t* pos);

ptree_node_t* parse_S(token_page_t page, size_t* pos);

token_t parse_eat(token_page_t page, size_t* pos, token_type tk_type){

    if (tk_type == page.tokens[*pos].type){
        printf("eaten: ");
        print_token(page.tokens[*pos]);
        printf("\n");
        *pos += 1;
        return page.tokens[*pos - 1];
    }
    else{
        printf("parsing error:\n");
        printf("recived token: ");
        print_token((token_t){.type = tk_type, .value = 0});
        printf(", but: ");
        print_token(page.tokens[*pos]);
        printf(" was expected\n");
        return (token_t) {.type = TOKEN_TYPE_ERROR};
    }
}

bool token_type_belongs_to(token_type tk_type, token_type accepting[], size_t count){
    for (size_t i = 0; i < count; ++i){
        if (accepting[i] == tk_type){
            return true;
        }
    }
    return false;
}

ptree_node_t* parse_binary_stacking_operation(token_page_t page, size_t* pos, token_type* accepting_tokens, size_t accepting_token_count, ptree_node_t* (*next_parse_level)(token_page_t, size_t*)){
    ptree_node_t* left;
    left = next_parse_level(page, pos);
    while (token_type_belongs_to(page.tokens[*pos].type, accepting_tokens, accepting_token_count)){
        
        ptree_node_t* new_node = (ptree_node_t*)malloc(sizeof(ptree_node_t));

        new_node->nodes[0] = left;

        new_node->token = parse_eat(page, pos, page.tokens[*pos].type);

        new_node->nodes[1] = next_parse_level(page, pos);

        left = new_node;
        left->node_count = 2;
    }

    return left;
}

ptree_node_t* parse_primary(token_page_t page, size_t* pos){
    ptree_node_t* node = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    if (page.tokens[*pos].type == TOKEN_TYPE_VALUE || page.tokens[*pos].type == TOKEN_TYPE_IDENTIFIER){
        node->token = parse_eat(page, pos, page.tokens[*pos].type);
        node->node_count = 0;
        return node;
    }
    if (page.tokens[*pos].type == TOKEN_TYPE_BRACKET_OPEN) {
        node->token = (token_t){.type = TOKEN_TYPE_BRACKETS};
        parse_eat(page, pos, TOKEN_TYPE_BRACKET_OPEN);
        node->nodes[0] = parse_expression(page, pos);
        parse_eat(page, pos, TOKEN_TYPE_BRACKET_CLOSE);
        node->node_count = 1;
        return node;
    }
}

ptree_node_t* parse_factor(token_page_t page, size_t* pos){
    ptree_node_t* node = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    if (page.tokens[*pos].type == TOKEN_TYPE_SUB){
        node->token = (token_t){.type = TOKEN_TYPE_VALUE_NEGATION};

        node->node_count = 1;
        
        parse_eat(page, pos, TOKEN_TYPE_SUB);
        node->nodes[0] = parse_primary(page, pos);

        return node;
    }
    if (page.tokens[*pos].type == TOKEN_TYPE_LOGICAL_NEGATION){
        node->token = (token_t){.type = TOKEN_TYPE_LOGICAL_NEGATION};

        node->node_count = 1;
        
        parse_eat(page, pos, TOKEN_TYPE_LOGICAL_NEGATION);
        node->nodes[0] = parse_primary(page, pos);

        return node;
    }

    return parse_primary(page, pos);

}

ptree_node_t* parse_term(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_MUL, TOKEN_TYPE_DIV}, 2, parse_factor);
}

ptree_node_t* parse_arithmetic_expression(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_ADD, TOKEN_TYPE_SUB}, 2, parse_term);
}

ptree_node_t* parse_comparison(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_BIGGER, TOKEN_TYPE_BIGGER_EQUAL, TOKEN_TYPE_SMALLER, TOKEN_TYPE_SMALLER_EQUAL}, 4, parse_arithmetic_expression);
}

ptree_node_t* parse_equality(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_EQUALITY}, 1, parse_comparison);
}

ptree_node_t* parse_logical_and(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_LOGICAL_AND}, 1, parse_equality);
}

ptree_node_t* parse_logical_or(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type[]){TOKEN_TYPE_LOGICAL_OR}, 1, parse_logical_and);
}

ptree_node_t* parse_expression(token_page_t page, size_t* pos){
    return parse_logical_or(page, pos);
}



bool is_first_S(token_type t){
    return t == TOKEN_TYPE_TYPE_WORD || t == TOKEN_TYPE_BLOCK_OPEN || t == TOKEN_TYPE_IF_WORD || t == TOKEN_TYPE_IDENTIFIER;
}



ptree_node_t* parse_Block(token_page_t page, size_t* pos){
    ptree_node_t* block = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    parse_eat(page, pos, TOKEN_TYPE_BLOCK_OPEN);
    
    block->token = (token_t){.type = TOKEN_TYPE_BLOCK};

    block->node_count = 0;

    while (is_first_S(page.tokens[*pos].type)){

        block->nodes[block->node_count] = parse_S(page, pos);
        block->node_count++;
    }
    parse_eat(page, pos, TOKEN_TYPE_BLOCK_CLOSE);

    return block;
}

ptree_node_t* build_from_token(token_t t){
    ptree_node_t* node = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    node->token = t;
    node->node_count = 0;
    return node;
}

ptree_node_t* parse_VarDeclaration(token_page_t page, size_t* pos){
    ptree_node_t* v = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    v->nodes[0] = build_from_token(parse_eat(page, pos, TOKEN_TYPE_TYPE_WORD));
    token_t id_tk = parse_eat(page, pos, TOKEN_TYPE_IDENTIFIER);
    v->nodes[1] = build_from_token(id_tk);
    v->token = (token_t){.type = TOKEN_TYPE_VAR_DECLARATION};
    parse_eat(page, pos, TOKEN_TYPE_VALUE_ASSIGN);
    v->nodes[2] = parse_expression(page, pos);
    parse_eat(page, pos, TOKEN_TYPE_STATEMENT_END);

    v->node_count = 3;
    return v;
}

ptree_node_t* parse_ValueAssign(token_page_t page, size_t* pos){
    ptree_node_t* v = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    token_t id_tk = parse_eat(page, pos, TOKEN_TYPE_IDENTIFIER);
    v->nodes[0] = build_from_token(id_tk);
    v->token = parse_eat(page, pos, TOKEN_TYPE_VALUE_ASSIGN);
    v->nodes[1] = parse_expression(page, pos);
    parse_eat(page, pos, TOKEN_TYPE_STATEMENT_END);

    v->node_count = 2;
    return v;
}


ptree_node_t* parse_IfStatement(token_page_t page, size_t* pos){
    ptree_node_t* if_node = (ptree_node_t*)malloc(sizeof(ptree_node_t));
    if_node->token = parse_eat(page, pos, TOKEN_TYPE_IF_WORD);
    parse_eat(page, pos, TOKEN_TYPE_BRACKET_OPEN);
    if_node->nodes[0] = parse_expression(page, pos);
    parse_eat(page, pos, TOKEN_TYPE_BRACKET_CLOSE);
    if_node->nodes[1] = parse_S(page, pos);
    if_node->node_count = 2;
    if (page.tokens[*pos].type == TOKEN_TYPE_ELSE_WORD){
        parse_eat(page, pos, TOKEN_TYPE_ELSE_WORD);
        if_node->token = (token_t){.type = TOKEN_TYPE_IF_ELSE_WORD};
        if_node->nodes[2] = parse_S(page,pos);
        if_node->node_count = 3;
    }

    return if_node;
}

ptree_node_t* parse_S(token_page_t page, size_t* pos){

    if (page.tokens[*pos].type == TOKEN_TYPE_BLOCK_OPEN){
        parse_Block(page, pos);
    }
    else if (page.tokens[*pos].type == TOKEN_TYPE_TYPE_WORD){
        parse_VarDeclaration(page,pos);
    }
    else if (page.tokens[*pos].type == TOKEN_TYPE_IF_WORD){
        parse_IfStatement(page, pos);
    }
    else if (page.tokens[*pos].type == TOKEN_TYPE_IDENTIFIER){
        parse_ValueAssign(page, pos);
    }
}



void print_out_tree_impl(ptree_node_t* tree, char* pref, int pref_end){
    printf("%s", pref);
    printf("-----> ");
    print_token(tree->token);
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

void print_out_tree(ptree_node_t* tree){
    char c[50] = {0};
    print_out_tree_impl(tree, c, 0);
}


int main(int arglen, char** args){
    token_page_t page = tokenize("{\
        if (a) {\
            int z = 12;\
        }\
        else {\
            f = 100;\
        }\
    }");
    print_out_token_page(page);
    printf("\n");
    size_t pos = 0;
    
    print_out_tree(parse_S(page, &pos));
    return 0;
}
