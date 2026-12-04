#ifndef FURBALL_SEM_ANALYZER
#define FURBALL_SEM_ANALYZER


#include "parser.h"
#include "lexer.h"
#include "hashmap.h"
#include "textout.h"

char* TEXT_START = NULL;

#define UNDEFINED_REF_ERROR_MSG "%s was not declared in this scope"
#define REDEFINITION_ERROR_MSG "Redefinition of: %s"



typedef struct map_list {
    hashmap_t map;
    struct map_list* next;
} map_list_t;


map_list_t* map_list_create(){
    map_list_t* new_node = (map_list_t*)malloc(sizeof(map_list_t));
    initializeHashMap(&new_node->map);
    new_node->next = NULL;
    return new_node;
}

map_list_t* map_list_append(map_list_t* ml){
    map_list_t* new_node = map_list_create();
    while (ml->next != NULL){
        ml = ml->next;
    }
    ml->next = new_node;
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
        map_value_t result = map_search(&ml->map, key);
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

bool analyze_scoped_node(astree_node_t* s, map_list_t* list);

bool analyze_unscoped_node(astree_node_t*s, map_list_t* list){
    map_list_t* list_end = map_list_end(list);
    for (int i = 0; i < s->node_count; ++i){
        astree_node_t* node = s->nodes[i];
        if (node->type == AST_BINARY_OP){
            analyze_unscoped_node(node->nodes[AST_BINARY_OP_CHILD_LEFT], list);
            analyze_unscoped_node(node->nodes[AST_BINARY_OP_CHILD_RIGHT], list);
        }
        if (node->type == AST_VAR_DECL){
            analyze_unscoped_node(node->nodes[AST_VAR_DECL_CHILD_EXPRESSION], list);

            map_value_t v = list_wide_search(list, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);
            if (!map_is_no_value(v)){
                print_located_error_msg(node->text_location, ERROR_HEADLINE, REDEFINITION_ERROR_MSG, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);
            }
            else {
                map_insert(&list_end->map, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name, (map_value_t){.type = node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_word.type});
            }
        }
        if (node->type == AST_VALUE_ASSIGN){
            map_value_t v = list_wide_search(list, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

            if (map_is_no_value(v)){
                print_located_error_msg(node->text_location, ERROR_HEADLINE, UNDEFINED_REF_ERROR_MSG, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);
            }

            analyze_unscoped_node(node->nodes[AST_VALUE_ASSIGN_CHILD_EXPRESSION], list);
        }
        if (node->type == AST_FUNCTION_DECL){
            map_list_append(list);

            analyze_unscoped_node(node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK], list);
            analyze_unscoped_node(node->nodes[AST_FUNCTION_DECL_CHILD_STATEMENT], list);

            map_list_delete_end(list);
        }
        if (node->type == AST_IF_STATEMENT){
            analyze_scoped_node(node->nodes[AST_IF_STATEMENT_CHILD_STATEMENT], list);
            analyze_scoped_node(node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT], list);
        }
        if (node->type == AST_IDENTIFIER){
            map_value_t v = list_wide_search(list, node->node_type_specific.id.name);
            if (map_is_no_value(v)){
                print_located_error_msg(node->text_location, ERROR_HEADLINE, UNDEFINED_REF_ERROR_MSG, node->node_type_specific.id.name);
            }
        }
        if (node->type == AST_PARAM){
            map_insert(&list_end->map, node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name, (map_value_t){.type = node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_word.type});
        }
    }
    return true;
}

bool analyze_scoped_node(astree_node_t* s, map_list_t* list){
    if (s == NULL){return true;}
    map_list_append(list);
    analyze_unscoped_node(s, list);
    map_list_delete_end(list);
    return true;
}

bool analyze(astree_node_t* s){
    map_list_t* ml = map_list_create();
    analyze_scoped_node(s, ml);
    return true;
}

#endif