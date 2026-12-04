#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>


#include "lexer.h"
#include "parser.h"
#include "sem_anal.h"
#include "textout.h"





int main(int argc, char** argv){
    
    char* filepath = argv[1];
    
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file> [-l] [-p]\n", argv[0]);
        return 1;
    }

    FILE *file = fopen(filepath, "r");

    if (file == NULL) {
        perror(filepath);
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
    


    token_page_t page = tokenize(filepath);
    if (do_print_lexer_out) print_out_token_page(page);
    printf("\n\n");
    size_t pos = 0;


    

    astree_node_t* s_tree = parse_program(page, &pos);
    if (do_print_parser_out) {print_out_tree(s_tree);}



    analyze(s_tree);

    

    free(text);
    fclose(file);
    return 0;
}
