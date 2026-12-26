#include "parser.h"
#include "textout.h"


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
    node->map_list = NULL;
    node->is_l_side = false;
    memset(&node->node_type_specific, 0, sizeof(node_specifics_t));
    if (node->node_count > 0){
        node->nodes = (astree_node_t**)malloc(sizeof(astree_node_t*) * node->node_count);
    }
    node->nodes_allocated = node->node_count;

    node->result_expression_type = (type_t){.word = T_ERROR};
    node->type = type;
    return node;
}

void free_astree(astree_node_t* node){
    if (node == NULL){return;}
    for (size_t i = 0; i < node->node_count; ++i){
        free_astree(node->nodes[i]);
    }

    if (node->type == AST_LITERAL && node->node_type_specific.lit.literal_type == LIT_STRING){
        dyn_str_d_free(node->node_type_specific.lit.literal_value.string_value);
    }
    free(node->nodes);
    free(node);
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
        node->node_type_specific.lit.type_word = T_UNKNOWN_NUMERIC;
        break;
    case LIT_CHAR:
        node->node_type_specific.lit.literal_value.char_value = *(char*)value;
        node->node_type_specific.lit.type_word = T_CHAR;
        break;
    case LIT_FLOAT:
        node->node_type_specific.lit.literal_value.float_value = *(float*)value;
        node->node_type_specific.lit.type_word = T_UNKNOWN_NUMERIC;
        break;
    case LIT_STRING:
        node->node_type_specific.lit.literal_value.string_value = dyn_str_duplicate(*(dyn_string_t*)value);
        node->node_type_specific.lit.type_word = T_ARRAY;
        break;
    default:
        break;
    }
    return node;
}

astree_node_t* parse_expression(token_page_t page, size_t* pos);

astree_node_t* parse_statement(token_page_t page, size_t* pos);

astree_node_t* parse_array_value_block(token_page_t page, size_t* pos);

token_t parse_eat(token_page_t page, size_t* pos, token_type_t tk_type){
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
        print_located_error_msg(page.tokens[*pos].text_location, ERROR_HEADLINE, "Unexpected token: %s, Expected: %s", token_to_str(page.tokens[*pos]).data, token_to_str((token_t){.type = tk_type, .value = {.i = 0}}));

        return (token_t) {.type = TK_ERROR};
    }
}

bool token_type_belongs_to(token_type_t tk_type, const token_type_t accepting[], size_t count){
    for (size_t i = 0; i < count; ++i){
        if (accepting[i] == tk_type){
            return true;
        }
    }
    return false;
}



astree_node_t* parse_pack_like(token_page_t page, size_t* pos, token_type_t open_type, token_type_t close_type, token_type_t separator_type, astree_node_type_t result_type,
                                astree_node_t* (*inner_parser)(token_page_t, size_t*), const token_type_t inner_types[], size_t inner_types_count){
    
    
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

    //printf("pack ended with: %s\n", token_to_str((token_t){.type = close_type}));
    parse_eat(page, pos, close_type);
    //block->node_count = i;
    return block;
}



astree_node_t* parse_binary_stacking_operation(token_page_t page, size_t* pos, token_type_t* accepting_tokens, size_t accepting_token_count,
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




astree_node_t* parse_function_call_pack(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BRACKET_OPEN, TK_BRACKET_CLOSE, TK_COMMA, AST_FUNCTION_CALL_PARAM_PACK,
                            parse_expression, EXPRESSION_FIRST, sizeof(EXPRESSION_FIRST));
}

astree_node_t* parse_call(token_page_t page, size_t* pos){
    token_t id_tk = parse_eat(page, pos, TK_IDENTIFIER);

    astree_node_t* v = create_node(AST_FUNCTION_CALL, id_tk.text_location);
    v->nodes[0] = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(v->nodes[0]->node_type_specific.id.name, id_tk.value.s.data);
    v->nodes[1] = parse_function_call_pack(page, pos);
    return v;
}

astree_node_t* parse_type(token_page_t page, size_t* pos){
    astree_node_t* type_node = create_node(AST_TYPE, page.tokens[*pos].text_location);
    
    type_t res_type = type_empty();
    
    if (page.tokens[*pos].type == TK_MUT_WORD){
        parse_eat(page, pos, TK_MUT_WORD);
        res_type.is_mutable = true;
    }
    else if (page.tokens[*pos].type == TK_CONST_WORD){
        parse_eat(page, pos, TK_CONST_WORD);
        res_type.is_mutable = false;
    }

    if (page.tokens[*pos].type == TK_ARROW){
        parse_eat(page, pos, TK_ARROW);
        res_type.word = T_PTR;
        astree_node_t* source_n = parse_type(page, pos);
        res_type.ptr_target = &source_n->node_type_specific.type_node.type;
    }
    else {
        token_t tk = parse_eat(page, pos, TK_TYPE_WORD);
        res_type.word = tk.value.type_word;

        if (page.tokens[*pos].type == TK_SQUARE_OPEN){
            parse_eat(page, pos, TK_SQUARE_OPEN);

            size_t size = 0;

            if (page.tokens[*pos].type == TK_INT_LITERAL){
                size = parse_eat(page, pos, TK_INT_LITERAL).value.i;
            }
            parse_eat(page, pos, TK_SQUARE_CLOSE);
            type_t* a_type = (type_t*)malloc(sizeof(type_t));
            *a_type = res_type;
            
            res_type.array_size = size;
            res_type.word = T_ARRAY;
            res_type.is_mutable = true;
            res_type.ptr_target = a_type;
        }
    }
    


    type_node->node_type_specific.type_node.type = res_type;
    return type_node;
}

astree_node_t* parse_id(token_page_t page, size_t* pos){
    if (page.tokens[*pos + 1].type == TK_BRACKET_OPEN){
        return parse_call(page, pos);
    }
    else {
        token_t tk = parse_eat(page, pos, TK_IDENTIFIER);
        astree_node_t* node = create_node(AST_IDENTIFIER, tk.text_location);
        strcpy(node->node_type_specific.id.name, tk.value.s.data);
        return node;
    }
}



astree_node_t* parse_primary(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_IDENTIFIER){
        return parse_id(page, pos);
    }
    else if (page.tokens[*pos].type == TK_SQUARE_OPEN){
        return parse_array_value_block(page, pos);
    }
    else if (page.tokens[*pos].type == TK_INT_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_INT_LITERAL);
        astree_node_t* node = create_literal(LIT_INT, &lit_tk.value.i, lit_tk.text_location);
        
        return node;
    }
    else if (page.tokens[*pos].type == TK_CHAR_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_CHAR_LITERAL);
        astree_node_t* node = create_literal(LIT_CHAR, &lit_tk.value.c, lit_tk.text_location);
        
        return node;
    }
    else if (page.tokens[*pos].type == TK_FLOAT_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_FLOAT_LITERAL);
        astree_node_t* node = create_literal(LIT_FLOAT, &lit_tk.value.f, lit_tk.text_location);
        
        return node;
    }
    else if (page.tokens[*pos].type == TK_STRING_LITERAL){
        token_t lit_tk = parse_eat(page, pos, TK_STRING_LITERAL);
        astree_node_t* node = create_node(AST_ARRAY_VALUE_BLOCK, lit_tk.text_location);

        for (int i = 0; i < lit_tk.value.s.size; ++i){
            char c = lit_tk.value.s.data[i];
            *node_new_extra_child(node) = create_literal(LIT_CHAR, &c, lit_tk.text_location);
        }

        char null_char = '\0';
        *node_new_extra_child(node) = create_literal(LIT_CHAR, &null_char, lit_tk.text_location);

        return node;
    }
    else if (page.tokens[*pos].type == TK_BRACKET_OPEN) {
        token_t open_tk = parse_eat(page, pos, TK_BRACKET_OPEN);
        astree_node_t* node = create_node(AST_UNARY_OP, open_tk.text_location);
        node->node_type_specific.unary.unary_type = UN_BRACKETS;
        
        node->nodes[0] = parse_expression(page, pos);
        parse_eat(page, pos, TK_BRACKET_CLOSE);
        node->node_count = 1;
        return node;
    }

    print_located_error_msg(page.tokens[*pos].text_location, ERROR_HEADLINE, "Exited primary inner parsing function without returning");

    return NULL;
}

astree_node_t* parse_preprimary(token_page_t page, size_t* pos){
    astree_node_t* prim = parse_primary(page, pos);
    if (page.tokens[*pos].type == TK_ARROW){
        token_t ar_tk = parse_eat(page, pos, TK_ARROW);
        if (page.tokens[*pos].type == TK_SQUARE_OPEN){
            token_t sq_tk = parse_eat(page, pos, TK_SQUARE_OPEN);
            astree_node_t* deref_node = create_node(AST_UNARY_OP, ar_tk.text_location);
            deref_node->node_type_specific.unary.unary_type = UN_DEREFERNECE;
            astree_node_t* bin_node = create_node(AST_BINARY_OP, ar_tk.text_location);
            deref_node->nodes[0] = bin_node;
            bin_node->nodes[AST_BINARY_OP_CHILD_LEFT] = prim;
            bin_node->nodes[AST_BINARY_OP_CHILD_RIGHT] = parse_expression(page, pos);
            parse_eat(page, pos, TK_SQUARE_CLOSE);
            return deref_node;
        }
        else{ 
            astree_node_t* node = create_node(AST_UNARY_OP, ar_tk.text_location);
            node->nodes[0] = prim;
            node->node_type_specific.unary.unary_type = UN_DEREFERNECE;
            return node;
        }
    }
    else if (page.tokens[*pos].type == TK_SQUARE_OPEN){
        token_t sq_tk = parse_eat(page, pos, TK_SQUARE_OPEN);

        astree_node_t* nd = create_node(AST_ARRAY_LOOKUP, sq_tk.text_location);
        nd->nodes[AST_ARRAY_LOOKUP_CHILD_PRIMARY] = prim;
        nd->nodes[AST_ARRAY_LOOKUP_CHILD_IDX] = parse_expression(page, pos);
        
        parse_eat(page, pos, TK_SQUARE_CLOSE);
        return nd;
    }
    else{
        return prim;
    }
}

astree_node_t* parse_factor(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_SUB){

        token_t subtk = parse_eat(page, pos, TK_SUB);

        astree_node_t* node = create_node(AST_UNARY_OP, subtk.text_location);
        node->node_type_specific.unary.unary_type = UN_VALUE_NEGATION;
        
        
        node->nodes[0] = parse_factor(page, pos);

        return node;
    }
    if (page.tokens[*pos].type == TK_LOGICAL_NEGATION){
        token_t neg_tk = parse_eat(page, pos, TK_LOGICAL_NEGATION);
        astree_node_t* node = create_node(AST_UNARY_OP, neg_tk.text_location);
        node->node_type_specific.unary.unary_type = UN_LOGICAL_NEGATION;
        
        
        node->nodes[0] = parse_factor(page, pos);

        return node;
    }
    if (page.tokens[*pos].type == TK_ARROW){
        token_t add_tk = parse_eat(page, pos, TK_ARROW);
        astree_node_t* node = create_node(AST_UNARY_OP, add_tk.text_location);
        node->node_type_specific.unary.unary_type = UN_ADDRESS_OF;
        
        node->nodes[0] = parse_factor(page, pos);

        return node;
    }
    
    return parse_preprimary(page, pos);

}

astree_node_t* parse_prefactor(token_page_t page, size_t* pos){
    astree_node_t* factr = parse_factor(page, pos);
    while (page.tokens[*pos].type == TK_AS_WORD){
        token_t as_tk = parse_eat(page, pos, TK_AS_WORD);
        astree_node_t* as_node = create_node(AST_AS_NODE, as_tk.text_location);
        
        as_node->nodes[AST_AS_NODE_CHILD_INNER_PRIMARY] = factr;

        as_node->nodes[AST_AS_NODE_CHILD_RESULT_TYPE] = parse_type(page, pos);

        factr = as_node;
    }

    return factr;
}

astree_node_t* parse_term(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_MUL, TK_DIV}, 2, parse_prefactor);
}

astree_node_t* parse_arithmetic_expression(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_ADD, TK_SUB}, 2, parse_term);
}

astree_node_t* parse_comparison(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_BIGGER, TK_BIGGER_EQUAL, TK_SMALLER, TK_SMALLER_EQUAL}, 4, parse_arithmetic_expression);
}

astree_node_t* parse_equality(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_EQUALITY, TK_INEQUALITY}, 2, parse_comparison);
}

astree_node_t* parse_logical_and(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_LOGICAL_AND}, 1, parse_equality);
}

astree_node_t* parse_logical_or(token_page_t page, size_t* pos){
    return parse_binary_stacking_operation(page, pos, (token_type_t[]){TK_LOGICAL_OR}, 1, parse_logical_and);
}

astree_node_t* parse_expression(token_page_t page, size_t* pos){
    return parse_logical_or(page, pos);
}







astree_node_t* parse_parameter(token_page_t page, size_t* pos){

    astree_node_t* node = create_node(AST_PARAM, page.tokens[*pos].text_location);

    node->nodes[AST_PARAM_CHILD_TYPE_WORD] = parse_type(page, pos);

    token_t id_tk =  parse_eat(page, pos, TK_IDENTIFIER);
    
    
    node->nodes[AST_PARAM_CHILD_ID] = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name, id_tk.value.s.data);
    
    return node;
}


astree_node_t* parse_block(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BLOCK_OPEN, TK_BLOCK_CLOSE, TK_NO_TOKEN, AST_BLOCK,
        parse_statement, STATEMENT_FIRST, sizeof(STATEMENT_FIRST));
}


astree_node_t* parse_param_pack(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_BRACKET_OPEN, TK_BRACKET_CLOSE, TK_COMMA, AST_FUNCTION_DECL_PARAM_PACK,
        parse_parameter, TYPE_FIRST, TYPE_FIST_COUNT);
}

astree_node_t* parse_array_value_block(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_SQUARE_OPEN, TK_SQUARE_CLOSE, TK_COMMA, AST_ARRAY_VALUE_BLOCK,
        parse_expression, EXPRESSION_FIRST, sizeof(EXPRESSION_FIRST));
}

astree_node_t* parse_var_declaration(token_page_t page, size_t* pos){


    astree_node_t* v = create_node(AST_VAR_DECL, page.tokens[*pos].text_location);
    v->nodes[0] = parse_type(page, pos);

    

    token_t id_tk = parse_eat(page, pos, TK_IDENTIFIER);

    v->nodes[1] = create_node(AST_IDENTIFIER, id_tk.text_location);
    strcpy(v->nodes[1]->node_type_specific.id.name, id_tk.value.s.data);

    if (page.tokens[*pos].type == TK_STATEMENT_END){
        parse_eat(page, pos, TK_STATEMENT_END);
        v->nodes[2] = create_node(AST_ERROR, id_tk.text_location);
        return v;
    }

    parse_eat(page, pos, TK_VALUE_ASSIGN);

    v->nodes[2] = parse_expression(page, pos);
    parse_eat(page, pos, TK_STATEMENT_END);

    return v;
}


astree_node_t* parse_assign_core(token_page_t page, size_t* pos){
    astree_node_t* v = create_node(AST_VALUE_ASSIGN, page.tokens[*pos].text_location);

    v->nodes[0] = parse_expression(page, pos);
    v->nodes[0]->is_l_side = true;
    parse_eat(page, pos, TK_VALUE_ASSIGN);
    v->nodes[1] = parse_expression(page, pos);
    
    return v;
}


astree_node_t* parse_assign(token_page_t page, size_t* pos){
    astree_node_t* v = parse_assign_core(page, pos);
    parse_eat(page, pos, TK_STATEMENT_END);
    return v;
}

astree_node_t* parse_assign_or_call(token_page_t page, size_t* pos){
    if (page.tokens[*pos + 1].type == TK_BRACKET_OPEN){
        astree_node_t* call = parse_call(page, pos);
        parse_eat(page, pos, TK_STATEMENT_END);
        return call;
    }
    else {
        return parse_assign(page, pos);
    }

    print_located_error_msg(page.tokens[*pos].text_location, ERROR_HEADLINE, "Could not decipher assign or call");

    return NULL;
}



astree_node_t* parse_if_statement(token_page_t page, size_t* pos){

    token_t if_tk = parse_eat(page, pos, TK_IF_WORD);

    astree_node_t* if_node = create_node(AST_IF_STATEMENT, if_tk.text_location);

    
    //parse_eat(page, pos, TK_BRACKET_OPEN);

    if_node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION] = parse_expression(page, pos);

    //parse_eat(page, pos, TK_BRACKET_CLOSE);

    if_node->nodes[AST_IF_STATEMENT_CHILD_BODY_STATEMENT] = parse_statement(page, pos);
    if_node->node_type_specific.if_statement.has_else = false;

    if_node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT] = create_node(AST_ERROR, if_tk.text_location);

    if (page.tokens[*pos].type == TK_ELSE_WORD){
        free_astree(if_node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT]);
        parse_eat(page, pos, TK_ELSE_WORD);
        if_node->node_type_specific.if_statement.has_else = true;
        if_node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT] = parse_statement(page,pos);
    }

    return if_node;
}


astree_node_t* parse_while_statement(token_page_t page, size_t* pos){
    token_t while_tk = parse_eat(page, pos, TK_WHILE_WORD);

    astree_node_t* while_node = create_node(AST_WHILE_STATEMENT, while_tk.text_location);

    //parse_eat(page, pos, TK_BRACKET_OPEN);

    while_node->nodes[AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION] = parse_expression(page, pos);

    //parse_eat(page, pos, TK_BRACKET_CLOSE);

    while_node->nodes[AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT] = parse_statement(page, pos);

    return while_node;
}


astree_node_t* parse_for_statement(token_page_t page, size_t* pos){
    token_t for_tk = parse_eat(page, pos, TK_FOR_WORD);
    parse_eat(page, pos, TK_BRACKET_OPEN);
    
    
    astree_node_t* block_node = create_node(AST_BLOCK, for_tk.text_location);
    
    *node_new_extra_child(block_node) = parse_var_declaration(page, pos);
    
    astree_node_t* while_node = create_node(AST_WHILE_STATEMENT, for_tk.text_location);
    while_node->nodes[AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION] = parse_expression(page, pos);
    parse_eat(page, pos, TK_STATEMENT_END);
    
    astree_node_t* inner_block = create_node(AST_BLOCK, for_tk.text_location);
    astree_node_t* cycle_statement = parse_assign_core(page, pos);
    parse_eat(page, pos, TK_BRACKET_CLOSE);
    *node_new_extra_child(inner_block) = parse_statement(page, pos);
    *node_new_extra_child(inner_block) = cycle_statement;
    
    while_node->nodes[AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT] = inner_block;
    
    *node_new_extra_child(block_node) = while_node;
    
    return block_node;
}


astree_node_t* parse_return_statement(token_page_t page, size_t* pos){
    token_t ret_tk = parse_eat(page, pos, TK_RETURN_WORD);
    astree_node_t* ret_node = create_node(AST_RETURN_STATEMENT, ret_tk.text_location);
    if (page.tokens[*pos].type == TK_STATEMENT_END){
        ret_node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR] = create_node(AST_ERROR, ret_tk.text_location);
    }
    else{
        ret_node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR] = parse_expression(page, pos);
    }
    parse_eat(page, pos, TK_STATEMENT_END);

    return ret_node;
}

astree_node_t* parse_break_statement(token_page_t page, size_t* pos){
    token_t tk = parse_eat(page, pos, TK_BREAK_WORD);
    astree_node_t* ret_node = create_node(AST_BREAK_NODE, tk.text_location);
    parse_eat(page, pos, TK_STATEMENT_END);

    return ret_node;
}

astree_node_t* parse_continue_statement(token_page_t page, size_t* pos){
    token_t tk = parse_eat(page, pos, TK_CONTINUE_WORD);
    astree_node_t* ret_node = create_node(AST_CONTINUE_NODE, tk.text_location);
    parse_eat(page, pos, TK_STATEMENT_END);

    return ret_node;
}

astree_node_t* parse_statement(token_page_t page, size_t* pos){
    if (page.tokens[*pos].type == TK_BLOCK_OPEN){
        return parse_block(page, pos);
    }
    else if (token_type_belongs_to(page.tokens[*pos].type, TYPE_FIRST, TYPE_FIST_COUNT)){
        return parse_var_declaration(page,pos);
    }
    else if (page.tokens[*pos].type == TK_IF_WORD){
        return parse_if_statement(page, pos);
    }
    else if (token_type_belongs_to(page.tokens[*pos].type, EXPRESSION_FIRST, EXPRESSION_FIRST_COUNT)){
        return parse_assign_or_call(page, pos);
    }
    else if (page.tokens[*pos].type == TK_WHILE_WORD){
        return parse_while_statement(page, pos);
    }
    else if (page.tokens[*pos].type == TK_FOR_WORD){
        return parse_for_statement(page, pos);
    }
    else if (page.tokens[*pos].type == TK_RETURN_WORD){
        return parse_return_statement(page, pos);
    }
    else if (page.tokens[*pos].type = TK_BREAK_WORD){
        return parse_break_statement(page, pos);
    }
    else if (page.tokens[*pos].type = TK_CONTINUE_WORD){
        return parse_continue_statement(page, pos);
    }
    else {
        print_located_error_msg(page.tokens[*pos].text_location, UNEXPECTED_ERROR_HEADLINE, "Statement start: %s unhandeled", token_to_str(page.tokens[*pos]).data);
    }
    

    return NULL;
}



astree_node_t* parse_function(token_page_t page, size_t* pos){


    token_t fn_tk = parse_eat(page, pos, TK_FUNCTION_WORD);

    astree_node_t* node = create_node(AST_FUNCTION_DECL, fn_tk.text_location);
    


    node->nodes[AST_FUNCTION_DECL_CHILD_ID] = node_from_id_token(parse_eat(page, pos, TK_IDENTIFIER));
    
    node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK] = parse_param_pack(page, pos);

    parse_eat(page, pos, TK_ARROW);

    node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD] = parse_type(page, pos);

    if (page.tokens[*pos].type == TK_STATEMENT_END){
        parse_eat(page, pos, TK_STATEMENT_END);
        node->node_type_specific.func_decl.is_forward_declare = true;
        node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT] = create_node(AST_ERROR, fn_tk.text_location);
    }
    else{
        node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT] = parse_statement(page, pos);
    }

    node->node_count = 4;

    return node;
}

astree_node_t* parse_top_level(token_page_t page, size_t* pos){
    astree_node_t* node = NULL;
    bool mark_external = false;
    bool mark_variadic = false;
    if (page.tokens[*pos].type == TK_EXTERNAL_WORD){
        parse_eat(page, pos, TK_EXTERNAL_WORD);
        mark_external = true;
    }

    if (page.tokens[*pos].type == TK_CVARIADIC_WORD){
        parse_eat(page, pos, TK_CVARIADIC_WORD);
        mark_variadic = true;
    }

    if (page.tokens[*pos].type == TK_TYPE_WORD){
        node = parse_var_declaration(page, pos);
    }
    else if (page.tokens[*pos].type == TK_FUNCTION_WORD){
        
        node = parse_function(page, pos);
        node->node_type_specific.func_decl.is_external = mark_external;
        node->node_type_specific.func_decl.is_cvariadic = mark_variadic;
    }
    else {
        print_located_error_msg(page.tokens[*pos].text_location, UNEXPECTED_ERROR_HEADLINE, "Unexpected top level statement start: %s, means token is accepted as FIRST(TopLevel) but top level parsing function cant handle it", token_to_str(page.tokens[*pos]).data);
    }
    
    //print_located_error_msg(page.tokens[*pos].text_location, "Expected Variable or Function declaration, instead got: %s", token_to_str(page.tokens[*pos]));
    return node;
}


astree_node_t* parse_program(token_page_t page, size_t* pos){
    return parse_pack_like(page, pos, TK_NO_TOKEN, TK_END_OF_FILE, TK_NO_TOKEN, AST_PROGRAM,
                            parse_top_level, (token_type_t[]){TK_FUNCTION_WORD, TK_TYPE_WORD, TK_EXTERNAL_WORD}, 3);
}

void calculate_parrents(astree_node_t* node){
    if (node == NULL){return;}
    for (size_t i = 0; i < node->node_count; ++i){
        node->nodes[i]->parrent = node;
        calculate_parrents(node->nodes[i]);
    }
}

astree_node_t* parse_page(token_page_t page){
    size_t pos = 0;
    astree_node_t* tree = parse_program(page, &pos);
    tree->parrent = NULL;
    calculate_parrents(tree);
    return tree;
}
