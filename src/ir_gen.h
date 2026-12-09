#ifndef FURBALL_IR_GEN
#define FURBALL_IR_GEN

#include "parser.h"
#include "lexer.h"
#include "textout.h"

#define UNEXPECTED_ERROR_HEADLINE "\033[1;31mUNEXPECTED ERROR - \033[1;34mTHIS SHOULD NOT HAPPEN AND MEANS SOMETHING IS WRONG WITH THE COMPILER\033[0m"

char bin_op_to_str[][30] = {
    [OP_ADD] = "add",
    [OP_MUL] = "mul",
    [OP_DIV] = "div",
    [OP_EQUAL] = "icmp eq",
    [OP_BIGGER] = "icmp sgt",
    [OP_SMALLER] = "icmp slt",
    [OP_BIGGER_EQUAL] = "icmp sge",
    [OP_SMALLER_EQUAL] = "icmp sle",
    
    [OP_NOT_EQUAL] = "icmp ne"
};

static size_t r_count = 0;

static bool g_gen_block = false;
static bool queue_tab = false;


void ir_out(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    if (queue_tab){
        fputc('\t', file);
        queue_tab = false;
    }
    vfprintf(file, format, args);
    va_end(args);
}

void ir_out_no_indent(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
}

void ir_out_nl(FILE* file){
    fputc('\n', file);
    queue_tab = g_gen_block;
}

const char* type_node_to_str(astree_node_t* type_node){
    return t_word_to_str[type_node->node_type_specific.type_word.type];
}

void ir_out_indent_start(){
    g_gen_block = true;
}
void ir_out_indent_end(){
    queue_tab = false;
    g_gen_block = false;
}

ex_str_t get_tmp_rg(){
    ex_str_t ret_name = ex_str_create();
    ex_str_put(&ret_name, '%');
    char str[100];
    snprintf(str, sizeof(str), "tmp_%zu", r_count);
    ex_str_add(&ret_name, str);
    ex_str_add(&ret_name, "_val");
    r_count++;
    return ret_name;
}

static size_t label_count = 0;

ex_str_t get_unique_label(){
    ex_str_t ret_name = ex_str_create();
    char str[100];
    snprintf(str, sizeof(str), "label_%zu", label_count);
    ex_str_add(&ret_name, str);
    label_count++;
    return ret_name;
}

typedef struct {
    ex_str_t name;
    type_word_type_t type;
} gen_out_val_t;

ex_str_t gen_ir(FILE* file, astree_node_t* node);

void gen_func_decl(FILE* file, astree_node_t* node){
    ir_out(file, "define %s @%s", type_node_to_str(node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]), node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name);
        
    gen_ir(file, node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK]);
    ir_out(file,"{\nentry:");
    ir_out_indent_start();
    ir_out_nl(file);
    astree_node_t* pack = node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK];
    

    for (size_t i = 0; i < pack->node_count;++i){

        map_value_t mv = list_wide_search(pack->nodes[i]->map_list, pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        if (map_is_no_value(mv)){
            print_located_error_msg(pack->nodes[i]->text_location, UNEXPECTED_ERROR_HEADLINE, "NOT FOUND ID: %s", pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        }
        const char* type_str = t_word_to_str[pack->nodes[i]->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_word.type];
        ir_out(file, "%s = alloca %s", mv.unique_name.data, type_str);
        ir_out_nl(file);

        ex_str_t arg_reg_str = ex_str_create();
        ex_str_add(&arg_reg_str, "%arg_");
        ex_str_add(&arg_reg_str, pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);

        ir_out(file, "store %s %s, ptr %s", type_str, arg_reg_str.data, mv.unique_name.data);
        ir_out_nl(file);
    }

    
    ir_out_nl(file);
    ir_out_nl(file);

    gen_ir(file, node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT]);

    ir_out_indent_end();
    ir_out(file, "}\n");
}

void gen_func_decl_external(FILE* file, astree_node_t* node){
    ir_out(file, "declare %s @%s", type_node_to_str(node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]), node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name);
    gen_ir(file, node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK]);
    ir_out_nl(file);
    ir_out_nl(file);
}

void gen_ir_voided(FILE* file, astree_node_t* node){
    ex_str_t s = gen_ir(file, node);
    ex_str_d_free(s);
}

ex_str_t gen_ir(FILE* file, astree_node_t* node){

    switch (node->type)
    {
    case AST_PROGRAM:
    {
        for (size_t i = 0; i < node->node_count; ++i){
            gen_ir_voided(file, node->nodes[i]);
        }
        break;
    }
    case AST_FUNCTION_DECL:
    {   
        if (node->node_type_specific.func_decl.is_external){
            gen_func_decl_external(file, node);
        }
        else{
            gen_func_decl(file, node);
        }
        break;
    }
    case AST_FUNCTION_DECL_PARAM_PACK:
    {
        ir_out(file, "(");
        for (size_t i = 0; i < node->node_count;++i){
            gen_ir(file, node->nodes[i]);
            if (i != node->node_count - 1){
                ir_out(file, ", ");
            }
        }
        ir_out(file, ")");
        break;
    }
    case AST_PARAM:
    {
        gen_ir(file, node->nodes[AST_PARAM_CHILD_TYPE_WORD]);
        //map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        ir_out(file, " %%arg_%s", node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        break;
    }
    case AST_IDENTIFIER:
    {
        ex_str_t ex_s = get_tmp_rg();
        map_value_t search_res = list_wide_search(node->map_list, node->node_type_specific.id.name);
        ir_out(file, "%s = load %s, ptr %s", ex_s.data, t_word_to_str[search_res.tuple.type], search_res.unique_name.data);
        ir_out_nl(file);
        return ex_s;
        break;
    }
    case AST_TYPE_WORD:
    {
        ir_out(file, t_word_to_str[node->node_type_specific.type_word.type]);
        break;
    }
    case AST_BLOCK:
    {
        for (size_t i = 0; i < node->node_count; ++i){
            ex_str_d_free(
                gen_ir(file, node->nodes[i])
            );
        }
        break;
    }
    case AST_VAR_DECL:
    {
        ex_str_t expr_reg = gen_ir(file, node->nodes[AST_VAR_DECL_CHILD_EXPRESSION]);

        map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);

        ir_out(file, "%s = alloca %s", mv.unique_name.data, t_word_to_str[node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_word.type]);
        ir_out_nl(file);
        ir_out(file, "store %s %s, ptr %s", t_word_to_str[node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_word.type], expr_reg.data, mv.unique_name.data);
        ir_out_nl(file);

        ex_str_d_free(expr_reg);
        break;
    }
    case AST_LITERAL:
    {
        ex_str_t ex_s = ex_str_create();
        char val[50];
        sprintf(val, "%lli", node->node_type_specific.lit.literal_value.int_value);
        ex_str_add(&ex_s, val);
        return ex_s;
    }
    case AST_BINARY_OP:
    {
        ex_str_t rg = get_tmp_rg();
        ex_str_t left = gen_ir(file, node->nodes[AST_BINARY_OP_CHILD_LEFT]);
        ex_str_t right = gen_ir(file, node->nodes[AST_BINARY_OP_CHILD_RIGHT]);

        ir_out(file, "%s = %s %s %s, %s", rg.data, bin_op_to_str[node->node_type_specific.binary_op.op], t_word_to_str[node->result_expression_type], left.data, right.data);
        ir_out_nl(file);
        
        ex_str_d_free(left);
        ex_str_d_free(right);

        return rg;
    }
    case AST_RETURN_STATEMENT:
    {
        ex_str_t e = gen_ir(file, node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR]);
        ir_out(file, "ret %s %s", t_word_to_str[node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR]->result_expression_type], e.data);
        ir_out_nl(file);

        ex_str_d_free(e);
        break;
    }
    case AST_IF_STATEMENT:
    {
        ex_str_t cond = gen_ir(file, node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION]);

        ex_str_t then_label = get_unique_label();
        ex_str_t else_label = get_unique_label();
        ex_str_t merge_label = get_unique_label();

        ir_out(file, "br i1 %s, label %%%s, label %%%s", cond.data, then_label.data, else_label.data);
        ir_out_nl(file);

        ir_out_no_indent(file, "%s:\n", then_label.data);
        gen_ir_voided(file, node->nodes[AST_IF_STATEMENT_CHILD_BODY_STATEMENT]);
        ir_out(file, "br label %%%s", merge_label.data);
        ir_out_nl(file);

        ir_out_no_indent(file, "%s:\n", else_label.data);
        gen_ir_voided(file, node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT]);
        ir_out(file, "br label %%%s", merge_label.data);
        ir_out_nl(file);

        ir_out_no_indent(file, "%s:\n", merge_label.data);

        ex_str_d_free(cond);
        ex_str_d_free(then_label);
        ex_str_d_free(else_label);
        ex_str_d_free(merge_label);

        break;
    }
    case AST_VALUE_ASSIGN:
    {
        ex_str_t expr_reg = gen_ir(file, node->nodes[AST_VALUE_ASSIGN_CHILD_EXPRESSION]);
        map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

        if (map_is_no_value(mv)){ print_located_error_msg(node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->text_location, UNEXPECTED_ERROR_HEADLINE, "CANNOT BE FOUND"); }

        ir_out(file, "store %s %s, ptr %s", t_word_to_str[mv.tuple.type], expr_reg.data, mv.unique_name.data);
        ir_out_nl(file);

        ex_str_d_free(expr_reg);
        break;
    }
    case AST_FUNCTION_CALL:
    {
        astree_node_t* pack = node->nodes[AST_FUNCTION_CALL_CHILD_PARAM_PACK];
        map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);

        ex_str_t res_reg = get_tmp_rg();

        gen_list_t* expr_list = gen_list_create();

        for (size_t i = 0; i < pack->node_count; ++i){
            ex_str_t* str = (ex_str_t*)malloc(sizeof(ex_str_t));
            *str = gen_ir(file, pack->nodes[i]);
            ir_out_nl(file);
            gen_list_append(expr_list, str);
        }

        gen_list_t* current = expr_list->next;
        ir_out(file, "%s = call %s @%s(", res_reg.data, t_word_to_str[mv.tuple.next->type], node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
        for (size_t i = 0; i < pack->node_count; ++i){
            ir_out_no_indent(file, "%s %s", t_word_to_str[pack->nodes[i]->result_expression_type], ((ex_str_t*)(current->payload))->data);
            current = current->next;
            if (i != pack->node_count - 1){
                ir_out_no_indent(file, ", ");
            }
        }
        

        ir_out_no_indent(file, ")");
        ir_out_nl(file);

        current = expr_list->next;
        while (current != NULL){
            ex_str_p_free(current->payload);
            current = current->next;
        }

        gen_list_free(expr_list);

        return res_reg;
        break;
    }
    case AST_UNARY_OP:
    {
        return gen_ir(file, node->nodes[0]);
    }
    default:
        break;
    }

    return (ex_str_t){.data = NULL, .allocated_size = 0, .length = 0};

}

void gen(astree_node_t* tree, char* out_filename){

    FILE *file = fopen(out_filename, "w");

    if (file == NULL) {
        printf("Error opening file!\n");
        return;
    }
    gen_ir(file, tree);
    fclose(file);
}

#endif