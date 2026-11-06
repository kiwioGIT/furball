#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>

#include "lexer.h"
#include "parser.h"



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
    token_page_t page = tokenize("fn f(int x) -> int {\
        if (a) {\
            int z = 123 == qwe || qwe;\
        }\
        else {\
            f = 100;\
            int x = 3123;\
        }\
    }");
    print_out_token_page(page);
    printf("\n");
    size_t pos = 0;
    
    print_out_tree(parse_function(page, &pos));
    return 0;
}
