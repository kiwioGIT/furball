#include "sem_anal.h"

int gLastUID = 0;

ex_str_t get_unique_name(char* prefix){
    ex_str_t str = ex_str_create();
    char tmp[200];
    sprintf(tmp, "%%%s_%i_ptr", prefix, gLastUID++);
    ex_str_add(&str, tmp);
    return str;
}

map_list_t* map_list_create(){
    map_list_t* new_node = (map_list_t*)malloc(sizeof(map_list_t));
    new_node->map = (hashmap_t*)malloc(sizeof(hashmap_t));
    initializeHashMap(new_node->map);

    new_node->next = NULL;
    return new_node;
}

void map_list_append(map_list_t* ml){
    map_list_t* new_node = map_list_create();
    while (ml->next != NULL){
        ml = ml->next;
    }
    ml->next = new_node;
    //return new_node;
}

map_list_t* map_list_preapend_new(map_list_t* ml){
    map_list_t* new_node = map_list_create();
    new_node->next = ml;
    return new_node;
}

void map_list_delete_end(map_list_t* ml){
    map_list_t* prev = NULL;
    while (ml->next != NULL){
        prev = ml;
        ml = ml->next;
    }
    prev->next = NULL;
    free(ml);
}

map_value_t list_wide_search(map_list_t* ml, char* key){
    while (ml != NULL){
        map_value_t result = map_search(ml->map, key);
        if (!map_is_no_value(result)){
            return result;
        }
        ml = ml->next;
    }
    return MAP_NO_VALUE;
}

map_list_t* map_list_end(map_list_t* ml){
    while (ml->next != NULL){
        ml = ml->next;
    }
    return ml;
}



typedef struct anal_result {
    type_word_type_t result_type;
    bool success;
} anal_result_t;


anal_result_t analyze_node(astree_node_t *node, map_list_t* list){
    if (node == NULL){
        return (anal_result_t){.result_type = T_ERROR, .success = true};
    }
    node->map_list = list;
    switch (node->type)
    {
    case AST_BINARY_OP:{
        anal_result_t left = analyze_node(node->nodes[AST_BINARY_OP_CHILD_LEFT], list);
        anal_result_t right = analyze_node(node->nodes[AST_BINARY_OP_CHILD_RIGHT], list);

        anal_result_t res = {.result_type = T_ERROR, .success = false};
        if (left.result_type == right.result_type){
            res.result_type = left.result_type;
            node->result_expression_type = res.result_type;
        }
        else{
            text_location_t err_location = node->nodes[AST_BINARY_OP_CHILD_LEFT]->text_location;
            err_location.length = node->nodes[AST_BINARY_OP_CHILD_RIGHT]->text_location.in_line_pos - node->nodes[AST_BINARY_OP_CHILD_LEFT]->text_location.in_line_pos + node->nodes[AST_BINARY_OP_CHILD_RIGHT]->text_location.length;
            print_located_error_msg(err_location, ERROR_HEADLINE, "Operands not matching");
        }
        if (left.success == true && right.success == true){
            res.success = true;
        }
        
        return res;
        break;
    }
    case AST_VAR_DECL:{
        analyze_node(node->nodes[AST_VAR_DECL_CHILD_EXPRESSION], list);

        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = false};
        anal_result_t expr = analyze_node(node->nodes[AST_VAR_DECL_CHILD_EXPRESSION], list);
        map_value_t map_val = list_wide_search(list, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);

        if (!map_is_no_value(map_val)){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, REDEFINITION_ERROR_MSG, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);
        }
        else if (node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_word.type != expr.result_type) {
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to assign a value of type: %s to a variable of type: %s", t_word_to_str[expr.result_type], t_word_to_str[map_val.tuple.type]);
        }
        else {
            res.success = true;
        }
        
        map_value_t mv = {.tuple = type_tuple_single(node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_word.type), .unique_name = get_unique_name(node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name)};
        map_insert(list->map, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name, mv);

        return res;
        break;
    }
    case AST_VALUE_ASSIGN:{
        map_value_t v = list_wide_search(list, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        anal_result_t expr = analyze_node(node->nodes[AST_VALUE_ASSIGN_CHILD_EXPRESSION], list);

        node->result_expression_type = expr.result_type;
        
        if (map_is_no_value(v)){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, NOT_DECLARED_ERROR_MSG, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);
        }
        if (v.tuple.type != expr.result_type){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to assign a value of type: %s to a variable of type: %s", t_word_to_str[expr.result_type], t_word_to_str[v.tuple.type]);
        }
        res.success = res.success && expr.success;


        return res;
        break;
    }
    case AST_FUNCTION_DECL:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        map_list_t* new_list = map_list_preapend_new(list);

        //anal_result_t param_pack = analyze_node(node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK], list);
        

        astree_node_t* pack = node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK];

        type_tuple_t f_tuple = type_tuple_single(T_FUNCTION);

        type_tuple_append(&f_tuple, node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]->node_type_specific.type_word.type);

        for (int i = 0; i < pack->node_count; ++i){
            anal_result_t r = analyze_node(pack->nodes[i], new_list);
            type_tuple_append(&f_tuple, r.result_type);
            res.success = res.success && r.success;
        }

        map_value_t mv = {.tuple = f_tuple, .unique_name = get_unique_name(node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name)};
        map_insert(list->map, node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name, mv);

        anal_result_t statement = analyze_node(node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT], new_list);

        res.success = res.success && statement.success;

        return res;
        break;
    }
    case AST_IF_STATEMENT:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        anal_result_t cond = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION], list);

        anal_result_t statem = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_BODY_STATEMENT], map_list_preapend_new(list));
        anal_result_t else_stmnt = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT], map_list_preapend_new(list));

        res.success = res.success && cond.success && statem.success && else_stmnt.success;

        return res;
        break;
    }
    case AST_IDENTIFIER:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        map_value_t v = list_wide_search(list, node->node_type_specific.id.name);
        if (map_is_no_value(v)){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, NOT_DECLARED_ERROR_MSG, node->node_type_specific.id.name);
        }
        else{
            res.result_type = v.tuple.type;
            node->result_expression_type = res.result_type;
        } 
        return res;
        break;
    }
    case AST_PARAM:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = false};
        map_value_t mv = {.tuple = type_tuple_single(node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_word.type), .unique_name = get_unique_name(node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name)};
        map_insert(list->map, node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name, mv);
        res.result_type = node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_word.type;
        res.success = true;
        return res;
        break;
    }
    case AST_UNARY_OP:{
        anal_result_t res = analyze_node(node->nodes[0], list);
        node->result_expression_type = res.result_type;
        return res;
        break;
    }

    case AST_BLOCK:
    case AST_PROGRAM:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        map_list_t* new_list = map_list_preapend_new(list);
        for (int i = 0; i < node->node_count; ++i){
            anal_result_t r = analyze_node(node->nodes[i], new_list);
            res.success = res.success && r.success;
        }

        return res;
        break;
    }
    case AST_LITERAL:{
        node->result_expression_type = node->node_type_specific.lit.type_word;
        return (anal_result_t){.result_type = node->node_type_specific.lit.type_word, .success = true};
        break;
    }
    case AST_WHILE_STATEMENT:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        anal_result_t cond = analyze_node(node->nodes[AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION], map_list_preapend_new(list));
        anal_result_t statem = analyze_node(node->nodes[AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT], map_list_preapend_new(list));

        res.success = res.success && cond.success && statem.success;

        return res;
        break;
    }
    case AST_FUNCTION_CALL:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        
        map_value_t mv = list_wide_search(list, node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);


        if (map_is_no_value(mv)){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, NOT_DECLARED_ERROR_MSG, node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
            return res;
        }

        if (mv.tuple.type != T_FUNCTION){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "%s is not declared as a function", node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
            return res;
        }

        astree_node_t* pack = node->nodes[AST_FUNCTION_CALL_CHILD_PARAM_PACK];
        type_tuple_t* current_type = mv.tuple.next;
        res.result_type = current_type->type;
        
        
        for (int i = 0; i < pack->node_count; ++i){
            current_type = current_type->next;
            if (current_type == NULL){
                print_located_error_msg(pack->nodes[i]->text_location, ERROR_HEADLINE, "Unexpected argument -> Number of arguments not matching");
                res.success = false;
                break;
            }

            anal_result_t r = analyze_node(pack->nodes[i], list);

            if (r.result_type != current_type->type){
                print_located_error_msg(pack->nodes[i]->text_location, ERROR_HEADLINE, "Argument not matching, Expected: %s, but recived: %s", t_word_to_str[current_type->type], t_word_to_str[r.result_type]);
                res.success = false;
                break;
            }

            res.success = res.success && r.success && (r.result_type == current_type->type);
        }
        if (current_type->next != NULL){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Missing argument -> Number of arguments not matching");
            res.success = false;
        }

        return res;
        break;
    }
    case AST_RETURN_STATEMENT:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        astree_node_t* search_back = node;
        while (search_back->type != AST_FUNCTION_DECL && search_back != NULL){
            search_back = search_back->parrent;
        }
        if (search_back == NULL){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "No function for the return statement, This should not be possible to happen and indicates of deeper error");
            res.success = false;
            return res;
        }
        
        anal_result_t expr_res = analyze_node(node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR], list);

        const type_word_type_t f_type = search_back->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]->node_type_specific.type_word.type;

        if (f_type != expr_res.result_type){
            print_located_error_msg(node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR]->text_location,ERROR_HEADLINE, "Retrun expression not matching functions type, Expected: %s, but recived: %s", t_word_to_str[f_type], t_word_to_str[expr_res.result_type]);
            res.success = false;
            return res;
        }

        return res;
        break;
    }
    case AST_ERROR:
    {
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        return res;
    }
    default:
        //printf("Unhandled AST case: %i\n", node->type);
        break;
    }

    printf("Unexpectedly exited analyzer on AST case: %i\n", node->type);
    return (anal_result_t){.result_type = T_ERROR, .success = false};
}


bool analyze(astree_node_t* s){
    map_list_t* ml = map_list_create();
    anal_result_t res = analyze_node(s, ml);
    return res.success == true;
}