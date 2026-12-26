#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>


#define DO_IR_COMMENTS

#include "lexer.h"
#include "parser.h"
#include "sem_anal.h"
#include "textout.h"
#include "ir_gen.h"
#include "general.h"



int main(int argc, char** argv){

    char* filepath = argv[1];
    printf("EYO?\n");
    if (argc < 2) {
        fprintf(stderr, "usage: %s <file> [-l] [-p]\n", argv[0]);
        return 1;
    }

    char* out_file = "out.exe";

    bool do_print_lexer_out = false;
    bool do_print_parser_out = false;
    bool force_compile = false;
    bool do_optimize = false;
    optind = 2;
    int opt;
    while ((opt = getopt(argc, argv, "lpo:fO")) != -1) {
        switch (opt) {
        case 'l':
            do_print_lexer_out = true;
            break;
        case 'p':
            do_print_parser_out = true;
            break;
        case 'o':
            out_file = optarg;
            break;
        case 'f':
            force_compile = true;
            break;
        case 'O':
            do_optimize = true;
            break;
        default:
            break;
        }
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


    


    


    token_page_t page = tokenize(filepath);
    if (do_print_lexer_out) print_out_token_page(page);
    
    

    astree_node_t* s_tree = parse_page(page);

    TRASH* anal_trash = trash_create();
    bool success = analyze(s_tree, anal_trash);

    if (do_print_parser_out) {print_out_tree(s_tree);}

    
    
    if (success){
    }
    else {
        printf("\033[1;31m COMPILATION FAILED\033[0m\n");
    }
    
    

    if (success || force_compile){
        if (!success){
            printf("\033[1;33m FORCING THROUGH\033[0m\n");
        }
        char g_str[100] = {0};
        sprintf(g_str, "%s.ll", out_file);
        gen(s_tree, g_str);

        ex_str_t comp_comnd = ex_str_create();
        
        ex_str_addf(&comp_comnd, "clang -Wno-override-module %s -o %s", g_str, out_file);
        
        if (!do_optimize){
            ex_str_add(&comp_comnd, " -O0");
        }
        else{
            ex_str_add(&comp_comnd, " -O3");
        }

        int r = system(comp_comnd.data);
    }

    trash_destroy(anal_trash);
    free_astree(s_tree);

    free(text);
    fclose(file);
    return !success;
}
