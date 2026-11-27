#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "lexer.h"
#include "parser.h"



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


int main(int argc, char** argv){
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file> [-l] [-p]\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(argv[1], "r");

    if (file == NULL) {
        perror(argv[1]);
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
    
    //printf("%s\n\n", text);

    bool do_print_lexer_out = false;
    bool do_print_parser_out = false;
    
    optind = 2;
    int opt;
    while ((opt = getopt(argc, argv, "lp")) != -1) {
        switch (opt) {
        case 'l':
            do_print_lexer_out = true;
            break;
        case 'p':
            do_print_parser_out = true;
            break;
        default:
            break;
        }
    }
    
    token_page_t page = tokenize(text);
    if (do_print_lexer_out) print_out_token_page(page);
    printf("\n\n");
    size_t pos = 0;


    

    
    if (do_print_parser_out) {astree_node_t* s_tree = parse_program(page, &pos);print_out_tree(s_tree);}
    free(text);
    fclose(file);
    return 0;
}
