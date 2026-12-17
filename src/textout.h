#ifndef FURBALL_TEXTOUT
#define FURBALL_TEXTOUT

#include "lexer.h"
#include "parser.h"

void print_node(astree_node_t* node);
void print_op_type(bin_op_type_t op);

typedef struct st_string {
    char data[40];
} st_string_t;



#define ERROR_HEADLINE "\033[1;31mERROR\033[0m"
#define UNEXPECTED_ERROR_HEADLINE "\033[1;31mUNEXPECTED ERROR - \033[1;34mTHIS SHOULD NOT HAPPEN AND MEANS SOMETHING IS WRONG WITH THE COMPILER\033[0m"

void print_out_tree(astree_node_t* tree);
bool print_located_error_msg(text_location_t location, const char* headline, const char* format, ...);
void print_op_type(bin_op_type_t op);
void print_node(astree_node_t* node);
st_string_t token_to_str(token_t tk);
void print_token(token_t tk);
void print_out_token_page(token_page_t page);


extern const char t_word_str_name[][_TYPE_WORD_COUNT];

extern const char *node_type_str_names[AST_NODE_TYPE_COUNT];

_Static_assert(sizeof(node_type_str_names) / sizeof(node_type_str_names[0]) == AST_NODE_TYPE_COUNT, "node_type_str_names lookup table has incorrect size");

#endif