#ifndef FURBALL_SEM_ANALYZER
#define FURBALL_SEM_ANALYZER


#include "parser.h"
#include "lexer.h"
#include "hashmap.h"
#include "textout.h"
#include "general.h"


#define NOT_DECLARED_ERROR_MSG "%s was not declared in this scope"
#define REDEFINITION_ERROR_MSG "Redefinition of: %s"


map_value_t list_wide_search(map_list_t* ml, char* key);
bool analyze(astree_node_t* s, TRASH* t);

#endif