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



static void append_clang_arg(ex_str_t* command, const char* arg){
    bool needs_quotes = false;
    for (const char* p = arg; *p; ++p){
        if (*p == ' ' || *p == '\t' || *p == '&' || *p == '|' || *p == '<' || *p == '>' || *p == '(' || *p == ')' || *p == '^'){
            needs_quotes = true;
            break;
        }
    }

    if (!needs_quotes){
        ex_str_add(command, arg);
        return;
    }

    ex_str_put(command, '"');
    for (const char* p = arg; *p; ++p){
        if (*p == '"'){
            ex_str_put(command, '\\');
        }
        ex_str_put(command, *p);
    }
    ex_str_put(command, '"');
}

int main(int argc, char** argv){

    if (argc < 2) {
        fprintf(stderr, "usage: %s <file> [-l] [-p] [-f] [-O] [-o output] [-- clang-args...]\n", argv[0]);
        return 1;
    }

    char* filepath = argv[1];
    printf("EYO?\n");

    int furc_argc = argc;
    int clang_args_start = argc;
    for (int i = 2; i < argc; ++i){
        if (strcmp(argv[i], "--") == 0){
            furc_argc = i;
            clang_args_start = i + 1;
            break;
        }
    }

    char* out_file = "out.exe";

    bool do_print_lexer_out = false;
    bool do_print_parser_out = false;
    bool force_compile = false;
    bool do_optimize = false;
    optind = 2;
    int opt;
    while ((opt = getopt(furc_argc, argv, "lpo:fO")) != -1) {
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

        for (int i = clang_args_start; i < argc; ++i){
            ex_str_add(&comp_comnd, " ");
            append_clang_arg(&comp_comnd, argv[i]);
        }

        int r = system(comp_comnd.data);
    }

    trash_destroy(anal_trash);
    free_astree(s_tree);

    free(text);
    fclose(file);
    return !success;
}
