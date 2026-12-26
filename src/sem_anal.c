#include "sem_anal.h"

int gLastUID = 0;

static TRASH* anal_trash = NULL;

#define UNSUC_ERROR_RES (anal_result_t){.result_type.word = T_ERROR, .success = false}
#define SUC_ERROR_RES (anal_result_t){.result_type.word = T_ERROR, .success = true}

ex_str_t get_unique_name(char* prefix){
    ex_str_t str = ex_str_create();
    char tmp[200];
    sprintf(tmp, "%%%s_%i_ptr", prefix, gLastUID++);
    ex_str_add(&str, tmp);
    return str;
}

ex_str_t get_anal_unique_label(char* prefix){
    ex_str_t str = ex_str_create();
    char tmp[200];
    sprintf(tmp, "%s_%i", prefix, gLastUID++);
    ex_str_add(&str, tmp);
    return str;
}

map_list_t* map_list_create(){
    map_list_t* new_node = (map_list_t*)trashalloc(anal_trash, sizeof(map_list_t));
    new_node->map = (hashmap_t*)trashalloc(anal_trash, sizeof(hashmap_t));
    initializeHashMap(new_node->map);
    trash_q(anal_trash, new_node->map->arr);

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
    type_t result_type;
    bool success;
} anal_result_t;

bool is_t_word_numeric(type_word_type_t t_w){
    return
    t_w == T_I8 ||
    t_w == T_I16 ||
    t_w == T_I32 ||
    t_w == T_I64 ||
    t_w == T_UI8 ||
    t_w == T_UI16 ||
    t_w == T_UI32 ||
    t_w == T_UI64 ||
    t_w == T_F32 ||
    t_w == T_F64
    ;
}


void resolve_unknown_types(astree_node_t* node){
    for (size_t i = 0; i < node->node_count; ++i){
        if (node->nodes[i]->result_expression_type.word == T_UNKNOWN_NUMERIC) {
            if (is_t_word_numeric(node->result_expression_type.word)){
                node->nodes[i]->result_expression_type.word = node->result_expression_type.word;
            }
            else if (node->result_expression_type.word == T_ARRAY){
                node->nodes[i]->result_expression_type.word = node->result_expression_type.ptr_target->word;
            }
            else if (node->nodes[i]->type == AST_LITERAL && node->nodes[i]->node_type_specific.lit.literal_type == LIT_FLOAT){
                node->nodes[i]->result_expression_type.word = T_F64;
            }
            else {
                node->nodes[i]->result_expression_type.word = T_I32;
            }
        }
        else if (node->nodes[i]->result_expression_type.word == T_ARRAY && node->nodes[i]->result_expression_type.ptr_target->word == T_UNKNOWN_NUMERIC){
            if (node->result_expression_type.word == T_ARRAY){
                node->nodes[i]->result_expression_type.ptr_target = node->result_expression_type.ptr_target;
            }
        }
        
            
        resolve_unknown_types(node->nodes[i]);
    }
}


bool direct_conversion_possible(type_t from, type_t to){
    return true;
}

type_t get_bin_op_res_type(bin_op_type_t op, type_t left, type_t right){
    type_t t_source = left.word == T_UNKNOWN_NUMERIC ? right : left;
    if (left.word == T_ARRAY){

        type_t ret_t = left;
        ret_t.is_mutable = false;
        return ret_t;
    }
    switch (op)
    {
    case OP_BIGGER:
    case OP_BIGGER_EQUAL:
    case OP_SMALLER:
    case OP_SMALLER_EQUAL:
    case OP_EQUAL:
    case OP_NOT_EQUAL:
    case OP_LOGICAL_AND:
    case OP_LOGICAL_OR:
    {
        type_t ret_t = type_empty();
        ret_t.word = T_BOOL;
        ret_t.nullable = left.nullable || right.nullable;
        return ret_t;
    }
    case OP_ADD:
    case OP_DIV:
    case OP_MUL:
    case OP_SUB:
    {
        type_t ret_t = t_source;
        ret_t.nullable = left.nullable || right.nullable;
        return ret_t;
    }
    default:
        break;
    }
}

bool is_implicit_convertsion(type_t from, type_t to){
    if (from.word == T_PTR) return true;
    if (from.word == T_UNKNOWN_NUMERIC || to.word == T_UNKNOWN_NUMERIC || to.word == T_CVARIADIC) {return true;}
    if ((from.word == T_PTR || from.word == T_ARRAY) && (to.word == T_PTR || to.word == T_ARRAY)){
        return is_implicit_convertsion(*from.ptr_target, *to.ptr_target);
    }
    return from.word == to.word;
}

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
        if (is_implicit_convertsion(left.result_type, right.result_type)){
            res.result_type = get_bin_op_res_type(node->node_type_specific.binary_op.op, left.result_type, right.result_type);
            node->result_expression_type = res.result_type;
        }
        else{
            text_location_t err_location = node->nodes[AST_BINARY_OP_CHILD_LEFT]->text_location;
            err_location.length = node->nodes[AST_BINARY_OP_CHILD_RIGHT]->text_location.in_line_pos - node->nodes[AST_BINARY_OP_CHILD_LEFT]->text_location.in_line_pos + node->nodes[AST_BINARY_OP_CHILD_RIGHT]->text_location.length;
            print_located_error_msg(err_location, ERROR_HEADLINE, "Operands not matching, left %s, right: %s", t_word_str_name[left.result_type.word], t_word_str_name[right.result_type.word]);
        }
        if (left.success == true && right.success == true){
            res.success = true;
        }
        
        return res;
        break;
    }
    case AST_VAR_DECL:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = false};
        
        map_value_t map_val = list_wide_search(list, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);

        

        if (!map_is_no_value(map_val)){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, REDEFINITION_ERROR_MSG, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);
            return res;
        }

        map_value_t mv = {.tuple = type_tuple_single(node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type), .unique_name = get_unique_name(node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name)};
        
        
        

        if (node->nodes[AST_VAR_DECL_CHILD_EXPRESSION] == NULL || node->nodes[AST_VAR_DECL_CHILD_EXPRESSION]->type == AST_ERROR){
            res.success = true;
            return res;
        }

        anal_result_t expr = analyze_node(node->nodes[AST_VAR_DECL_CHILD_EXPRESSION], list);
        
        
        

        if (!is_implicit_convertsion(node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type, expr.result_type)) {
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to assign a value of type: %s to a variable of type: %s", t_word_str_name[expr.result_type.word], t_word_str_name[node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type.word]);
        }
        else {
            res.success = true;
        }
        
        
        if (mv.tuple.type.word == T_ARRAY && mv.tuple.type.array_size == 0){
            mv.tuple.type.array_size = expr.result_type.array_size;
            node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type.array_size = mv.tuple.type.array_size;
        }
        
        map_insert(list->map, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name, mv);
        node->result_expression_type = mv.tuple.type;
        //node->nodes[AST_VAR_DECL_CHILD_EXPRESSION]->result_expression_type = mval.tuple.type;
        resolve_unknown_types(node);
        

        
        return res;
        break;
    }
    case AST_VALUE_ASSIGN:{
        map_value_t v = list_wide_search(list, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        
        anal_result_t expr = analyze_node(node->nodes[AST_VALUE_ASSIGN_CHILD_EXPRESSION], list);
        
        anal_result_t ar = analyze_node(node->nodes[AST_VALUE_ASSIGN_CHILD_ID], list);
        node->result_expression_type = ar.result_type;
        
        
        if (!is_implicit_convertsion(ar.result_type, expr.result_type)){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to assign a value of type: %s to a variable of type: %s", t_word_str_name[expr.result_type.word], t_word_str_name[v.tuple.type.word]);
        }
        if (!ar.result_type.is_mutable){
            res.success = false;
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to assing a value to a imutable variable");
        }

        resolve_unknown_types(node);
        res.success = res.success && expr.success;


        return res;
        break;
    }
    case AST_FUNCTION_DECL:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        map_list_t* new_list = map_list_preapend_new(list);

        //anal_result_t param_pack = analyze_node(node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK], list);
        

        astree_node_t* pack = node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK];

        type_tuple_t f_tuple = type_tuple_single((type_t){ .word = T_FUNCTION});

        type_tuple_append(&f_tuple, node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]->node_type_specific.type_node.type);

        for (int i = 0; i < pack->node_count; ++i){
            anal_result_t r = analyze_node(pack->nodes[i], new_list);
            type_tuple_append(&f_tuple, r.result_type);
            res.success = res.success && r.success;
        }

        map_value_t mv = {.tuple = f_tuple, .unique_name = get_unique_name(node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name)};
        map_insert(list->map, node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name, mv);

        if (!node->node_type_specific.func_decl.is_external && !node->node_type_specific.func_decl.is_forward_declare){
            anal_result_t statement = analyze_node(node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT], new_list);
            res.success = res.success && statement.success;
        }

        

        return res;
        break;
    }
    case AST_IF_STATEMENT:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        anal_result_t cond = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION], list);

        anal_result_t statem = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_BODY_STATEMENT], map_list_preapend_new(list));

        if (node->node_type_specific.if_statement.has_else){
            anal_result_t else_stmnt = analyze_node(node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT], map_list_preapend_new(list));
            res.success = res.success && else_stmnt.success;
        }

        res.success = res.success && cond.success && statem.success;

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
        map_value_t mv = {.tuple = type_tuple_single(node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_node.type), .unique_name = get_unique_name(node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name)};
        map_insert(list->map, node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name, mv);
        res.result_type = node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_node.type;
        res.success = true;
        return res;
        break;
    }
    case AST_UNARY_OP:{
        anal_result_t inside_expr = analyze_node(node->nodes[0], list);
        switch (node->node_type_specific.unary.unary_type)
        {
        case UN_BRACKETS:
        case UN_LOGICAL_NEGATION:
        case UN_VALUE_NEGATION:
        {
            node->result_expression_type = inside_expr.result_type;
            return inside_expr;
            break;
        }
        case UN_ADDRESS_OF:
        {
            type_t r_t = type_simple(T_PTR);
            
            r_t.ptr_target = (type_t*)malloc(sizeof(type_t));//&inside_expr.result_type;
            *r_t.ptr_target = inside_expr.result_type;
            node->result_expression_type = r_t;

            if (node->nodes[0]->type != AST_IDENTIFIER && node->nodes[0]->type != AST_ARRAY_VALUE_BLOCK){
                print_located_error_msg(node->nodes[0]->text_location, ERROR_HEADLINE, "Address Of Operator needs a L Value Expression");
            }

            return (anal_result_t){.result_type = r_t, .success = inside_expr.success};
            break;
        }
        case UN_DEREFERNECE:
        {
            if (inside_expr.result_type.word != T_PTR){
                print_located_error_msg(node->text_location, ERROR_HEADLINE, "Trying to defeference non-pointer type");
                return (anal_result_t){.result_type = T_ERROR, .success = false};
            }
            node->result_expression_type = *inside_expr.result_type.ptr_target;
            return (anal_result_t){.success = inside_expr.success, .result_type = node->result_expression_type};
            break;
        }

        default:
            break;
        }
        print_located_error_msg(node->text_location, UNEXPECTED_ERROR_HEADLINE, "Unary expression should exist, but wasnt handeled");
        return (anal_result_t){.result_type.word = T_ERROR, .success = false};
        break;
    }

    case AST_BLOCK:
    case AST_PROGRAM:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        if (node->node_count == 0) {return res;}
        map_list_t* new_list = map_list_preapend_new(list);
        for (int i = 0; i < node->node_count; ++i){
            anal_result_t r = analyze_node(node->nodes[i], new_list);
            res.success = res.success && r.success;
        }

        return res;
        break;
    }
    case AST_LITERAL:{
        node->result_expression_type = type_simple(node->node_type_specific.lit.type_word);
        return (anal_result_t){.result_type = node->node_type_specific.lit.type_word, .success = true};
        break;
    }
    case AST_WHILE_STATEMENT:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};

        node->node_type_specific.loop.unique_name = get_anal_unique_label("loop");

        anal_result_t cond = analyze_node(node->nodes[AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION], map_list_preapend_new(list));
        anal_result_t statem = analyze_node(node->nodes[AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT], map_list_preapend_new(list));

        res.success = res.success && cond.success && statem.success;

        return res;
        break;
    }
    case AST_ARRAY_VALUE_BLOCK:{
        for (size_t i = 0; i < node->node_count; ++i){
            analyze_node(node->nodes[i], list);
        }
        node->result_expression_type = type_simple(T_ARRAY);
        node->result_expression_type.array_size = node->node_count;
        node->result_expression_type.ptr_target = &node->nodes[0]->result_expression_type;

        return (anal_result_t){.result_type = node->result_expression_type, .success= true};
        break;
    }
    case AST_FUNCTION_CALL:{
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        
        map_value_t mv = list_wide_search(list, node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);


        if (map_is_no_value(mv)){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, NOT_DECLARED_ERROR_MSG, node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
            return res;
        }

        if (mv.tuple.type.word != T_FUNCTION){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "%s is not declared as a function", node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
            return res;
        }

        astree_node_t* pack = node->nodes[AST_FUNCTION_CALL_CHILD_PARAM_PACK];
        type_tuple_t* current_type = mv.tuple.next;
        res.result_type = current_type->type;
        node->result_expression_type = res.result_type;
        
        
        for (int i = 0; i < pack->node_count; ++i){
            anal_result_t r = analyze_node(pack->nodes[i], list);
            if (current_type->type.word == T_CVARIADIC){
                res.success = res.success && r.success;
                continue;
            }
            current_type = current_type->next;

            
            if (current_type == NULL){
                print_located_error_msg(pack->nodes[i]->text_location, ERROR_HEADLINE, "Unexpected argument -> Number of arguments not matching");
                res.success = false;
                break;
            }

            

            if (!is_implicit_convertsion(r.result_type, current_type->type)){
                print_located_error_msg(pack->nodes[i]->text_location, ERROR_HEADLINE, "Argument not matching, Expected: %s, but recived: %s", t_word_str_name[current_type->type.word], t_word_str_name[r.result_type.word]);
                res.success = false;
                break;
            }

            if (pack->nodes[i]->result_expression_type.word == T_UNKNOWN_NUMERIC){
                pack->nodes[i]->result_expression_type.word = current_type->type.word;
            }
            

            res.success = res.success && r.success && (is_implicit_convertsion(r.result_type, current_type->type));
        }
        if (current_type != NULL && current_type->next != NULL && current_type->next->type.word != T_CVARIADIC){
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
        
        const type_t f_type = search_back->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]->node_type_specific.type_node.type;
        node->result_expression_type = f_type;

        astree_node_t* expr_node = node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR];
        bool has_expr = expr_node != NULL && expr_node->type != AST_ERROR;

        if (f_type.word == T_VOID){
            if (has_expr){
                print_located_error_msg(expr_node->text_location, ERROR_HEADLINE, "Void function cannot return a value");
                res.success = false;
                return res;
            }
            return res;
        }

        if (!has_expr){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Non-void function must return a value of type: %s", t_word_str_name[f_type.word]);
            res.success = false;
            return res;
        }

        anal_result_t expr_res = analyze_node(expr_node, list);
        if (!is_implicit_convertsion(expr_res.result_type, f_type)){
            print_located_error_msg(expr_node->text_location, ERROR_HEADLINE, "Retrun expression not matching functions type, Expected: %s, but recived: %s", t_word_str_name[f_type.word], t_word_str_name[expr_res.result_type.word]);
            res.success = false;
            return res;
        }

        resolve_unknown_types(node);

        return res;
        break;
    }
    case AST_ARRAY_LOOKUP:
    {
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        anal_result_t r_prim = analyze_node(node->nodes[AST_ARRAY_LOOKUP_CHILD_PRIMARY], list);
        anal_result_t r_idx = analyze_node(node->nodes[AST_ARRAY_LOOKUP_CHILD_IDX], list);

        if (node->nodes[AST_ARRAY_LOOKUP_CHILD_IDX]->result_expression_type.word == T_UNKNOWN_NUMERIC){
            node->nodes[AST_ARRAY_LOOKUP_CHILD_IDX]->result_expression_type.word = T_I32;
        }

        if (!is_int_type(r_idx.result_type.word)){
            print_located_error_msg(node->nodes[AST_ARRAY_LOOKUP_CHILD_IDX]->text_location, ERROR_HEADLINE, "Not an aray index, integer type expected");
            return UNSUC_ERROR_RES;
        }

        if (r_prim.result_type.word != T_ARRAY){
            print_located_error_msg(node->nodes[AST_ARRAY_LOOKUP_CHILD_PRIMARY]->text_location, ERROR_HEADLINE, "");
            return UNSUC_ERROR_RES;
        }

        node->result_expression_type = *r_prim.result_type.ptr_target;

        return (anal_result_t){.result_type = node->result_expression_type, .success = true};
    }
    case AST_ERROR:
    {
        printf("Trying to analyze AST_ERROR, ignoring..\n");
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        return res;
    }
    case AST_AS_NODE:
    {
        anal_result_t res = analyze_node(node->nodes[AST_AS_NODE_CHILD_INNER_PRIMARY], list);
        type_t desired_type = node->nodes[AST_AS_NODE_CHILD_RESULT_TYPE]->node_type_specific.type_node.type;

        node->result_expression_type = desired_type;

        if (direct_conversion_possible(res.result_type, desired_type)){

        }
        else{
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "Type: %s, cannot be directly interpreted as: %s", t_word_str_name[res.result_type.word], t_word_str_name[desired_type.word]);
            return (anal_result_t){.result_type = T_ERROR, .success = false};
        }

        return (anal_result_t){.result_type = desired_type, .success = res.success};

    }
    case AST_BREAK_NODE:
    {
        anal_result_t res = (anal_result_t){.result_type = T_ERROR, .success = true};
        astree_node_t* search_back = node;
        while (search_back->type != AST_WHILE_STATEMENT && search_back != NULL){
            search_back = search_back->parrent;
        }
        if (search_back == NULL){
            print_located_error_msg(node->text_location, ERROR_HEADLINE, "No loop for the break statement");
            res.success = false;
            return res;
        }
        node->node_type_specific.break_node.loop_unique_name = search_back->node_type_specific.loop.unique_name;
        return res;
        break;
    }
    case AST_CONTINUE_NODE:
    {
        break;
    }
    default:
        //printf("Unhandled AST case: %i\n", node->type);
        break;
    }

    printf("Unexpectedly exited analyzer on AST case id: %i, named: %s\n", node->type, node_type_str_names[node->type]);
    return (anal_result_t){.result_type = T_ERROR, .success = false};
}



bool analyze(astree_node_t* s, TRASH* t){
    anal_trash = t;
    map_list_t* ml = map_list_create();
    anal_result_t res = analyze_node(s, ml);

    resolve_unknown_types(s);
    printf("ANALYZED!\n");
    return res.success == true;
}
