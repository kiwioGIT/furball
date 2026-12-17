#ifndef FURBALL_IR_GEN
#define FURBALL_IR_GEN

#include "parser.h"
#include "lexer.h"
#include "textout.h"


static const char bin_op_to_ir_signed[][30] = {
    [OP_ADD] = "add",
    [OP_MUL] = "mul",
    [OP_DIV] = "sdiv",
    [OP_EQUAL] = "icmp eq",
    [OP_BIGGER] = "icmp sgt",
    [OP_SMALLER] = "icmp slt",
    [OP_BIGGER_EQUAL] = "icmp sge",
    [OP_SMALLER_EQUAL] = "icmp sle",
    
    [OP_NOT_EQUAL] = "icmp ne"
};

static const char bin_op_to_ir_unsigned[][30] = {
    [OP_ADD] = "add",
    [OP_MUL] = "mul",
    [OP_DIV] = "udiv",
    [OP_EQUAL] = "icmp eq",
    [OP_BIGGER] = "icmp ugt",
    [OP_SMALLER] = "icmp ult",
    [OP_BIGGER_EQUAL] = "icmp uge",
    [OP_SMALLER_EQUAL] = "icmp ule",
    
    [OP_NOT_EQUAL] = "icmp ne"
};

bool is_signed(type_word_type_t type_w){
    return !is_in(type_w, UNSIGNED_TYPE_WORDS, UNSIGNED_TYPE_WORDS_COUNT);
}

ex_str_t bin_op_to_ir(bin_op_type_t op, bool is_signed){

    ex_str_t out_str = ex_str_create();
    ex_str_add(&out_str, is_signed ? bin_op_to_ir_signed[op] : bin_op_to_ir_unsigned[op]);
    return out_str;
}

static const char t_word_to_ir[][_TYPE_WORD_COUNT] = {
    [T_ERROR]       = "ERROR_t",
    [T_UNKNOWN_NUMERIC] = "UNKNOWN_NUMERIC_t",

    [T_VOID]        = "void",

    [T_CHAR]        = "i8",

    [T_I8]          = "i8",
    [T_I16]         = "i16",
    [T_I32]         = "i32",
    [T_I64]         = "i64",

    [T_UI8]          = "i8",
    [T_UI16]         = "i16",
    [T_UI32]         = "i32",
    [T_UI64]         = "i64",
    
    [T_F32]         = "f32",
    [T_F64]         = "f64",

    [T_BOOL]        = "i1",

    [T_PTR]         = "ptr",

    [T_FUNCTION]    = "ERROR_t",
};

static size_t r_count = 0;

static bool g_gen_block = true;
static bool queue_tab = false;
static bool queue_nl = false;

static long last_nl_pos = 0;

void fputnl(FILE* file){
    fputc('\n', file);
    last_nl_pos = ftell(file);
}

void fput_indent(FILE* file){
    fputc(' ', file);
    fputc(' ', file);
    fputc(' ', file);
    fputc(' ', file);
}

void ir_out_no_indent_v(FILE* file, const char* format, va_list args){
    if (queue_nl){
        fputnl(file);
        queue_nl = false;
    }
    vfprintf(file, format, args);
}

void ir_out_no_indent(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    ir_out_no_indent_v(file, format, args);
    va_end(args);
}


void ir_out_v(FILE* file, const char* format, va_list args){
    if (queue_nl){
        fputnl(file);
        queue_nl = false;
    }
    if (queue_tab){
        fput_indent(file);
        queue_tab = false;
    }
    ir_out_no_indent_v(file, format, args);
}

void ir_out(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    ir_out_v(file, format, args);
    va_end(args);
}

void ir_out_nl(FILE* file){
    if (queue_nl){
        fputnl(file);
    }
    queue_nl = true;
    queue_tab = true;
}

void ir_out_no_indent_line(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    ir_out_no_indent_v(file, format, args);
    va_end(args);
    ir_out_nl(file);
}

void ir_out_line(FILE* file, const char* format, ...){
    va_list args;
    va_start(args, format);
    ir_out_v(file, format, args);
    va_end(args);
    ir_out_nl(file);
}

#define COMMENT_COLUMN 60



void ir_out_comment(FILE* file, const char* format, ...){

#ifndef DO_IR_COMMENTS
    return;
#endif

    long pos = ftell(file);

    int spaces = COMMENT_COLUMN - ((int)pos - (int)last_nl_pos);

    if (spaces > 0) {
        for (int i = 0; i < spaces; i++){
            fputc(' ', file);
        }
    }
    else {
        fputc(' ', file);
    }

    fputc(';', file);
    fputc(' ', file);
    va_list args;
    va_start(args, format);
    vfprintf(file, format, args);
    va_end(args);
}

const char* type_node_to_str(astree_node_t* type_node){
    return t_word_to_ir[type_node->node_type_specific.type_node.type.word];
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

static const int minimal_byte_size[_TYPE_WORD_COUNT] = {
    [T_ERROR]       = 0,
    [T_UNKNOWN_NUMERIC]     = 0,

    [T_VOID]        = 0,

    [T_CHAR]        = 1,

    [T_I8]          = 1,
    [T_I16]         = 2,
    [T_I32]         = 4,
    [T_I64]         = 8,

    [T_UI8]         = 1,
    [T_UI16]        = 2,
    [T_UI32]        = 4,
    [T_UI64]        = 8,

    [T_F32]         = 4,
    [T_F64]         = 8,

    [T_BOOL]        = 1,

    [T_FUNCTION]    = 0,

    [T_PTR]         = 8,
};



ex_str_t gen_conversion_ir(FILE* file, type_t source_type_total, ex_str_t source_rg, type_t desired_type_total){
    type_word_type_t desired_type = desired_type_total.word;
    type_word_type_t source_type = source_type_total.word;
    ex_str_t out_rg = get_tmp_rg();

    if (desired_type == T_BOOL){
        ir_out_line(file, "%s = icmp ne %s %s, 0", out_rg.data, t_word_to_ir[source_type], source_rg.data);
        return out_rg;
    }

    if (source_type == T_PTR){
        ir_out_line(file, "%s = ptrtoint ptr %s to %s", out_rg.data, source_rg.data, t_word_to_ir[desired_type]);
        return out_rg;
    }

    if (minimal_byte_size[source_type] < minimal_byte_size[desired_type]) {
        if (is_signed(source_type)){
            ir_out_line(file, "%s = sext %s %s to %s", out_rg.data, t_word_to_ir[source_type], source_rg.data, t_word_to_ir[desired_type]);
        }
        else {
            ir_out_line(file, "%s = zext %s %s to %s", out_rg.data, t_word_to_ir[source_type], source_rg.data, t_word_to_ir[desired_type]);
        }
        return out_rg;
    }
    else if (minimal_byte_size[source_type] > minimal_byte_size[desired_type]){
        ir_out_line(file, "%s = trunc %s %s to %s", out_rg.data, t_word_to_ir[source_type], source_rg.data, t_word_to_ir[desired_type]);
        return out_rg;
    }
    return source_rg;
}

ex_str_t gen_ir(FILE* file, astree_node_t* node);

void gen_func_decl(FILE* file, astree_node_t* node){
    ir_out_no_indent(file, "define %s @%s", type_node_to_str(node->nodes[AST_FUNCTION_DECL_CHILD_TYPE_WORD]), node->nodes[AST_FUNCTION_DECL_CHILD_ID]->node_type_specific.id.name);
    
    gen_ir(file, node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK]);

    ir_out_no_indent_line(file,"{\nentry:");
    astree_node_t* pack = node->nodes[AST_FUNCTION_DECL_CHILD_PARAM_PACK];

    
    for (size_t i = 0; i < pack->node_count;++i){

        map_value_t mv = list_wide_search(pack->nodes[i]->map_list, pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        if (map_is_no_value(mv)){
            print_located_error_msg(pack->nodes[i]->text_location, UNEXPECTED_ERROR_HEADLINE, "NOT FOUND ID: %s", pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        }
        const char* type_str = t_word_to_ir[pack->nodes[i]->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_node.type.word];
        ir_out_line(file, "%s = alloca %s", mv.unique_name.data, type_str);

        ex_str_t arg_reg_str = ex_str_create();
        ex_str_add(&arg_reg_str, "%arg_");
        ex_str_add(&arg_reg_str, pack->nodes[i]->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);

        ir_out_line(file, "store %s %s, ptr %s", type_str, arg_reg_str.data, mv.unique_name.data);
    }

    
    ir_out_nl(file);

    gen_ir(file, node->nodes[AST_FUNCTION_DECL_CHILD_BODY_STATEMENT]);

    ir_out_no_indent(file, "}\n");
    ir_out_nl(file);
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
        return EX_STR_EMPTY;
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

        return EX_STR_EMPTY;
        break;
    }
    case AST_FUNCTION_DECL_PARAM_PACK:
    {
        ir_out_no_indent(file, "(");
        for (size_t i = 0; i < node->node_count;++i){
            gen_ir(file, node->nodes[i]);
            if (i != node->node_count - 1){
                ir_out_no_indent(file, ", ");
            }
        }
        ir_out_no_indent(file, ")");
        return EX_STR_EMPTY;
        break;
    }
    case AST_PARAM:
    {
        //gen_ir(file, node->nodes[AST_PARAM_CHILD_TYPE_WORD]);
        ir_out(file, "%s", t_word_to_ir[node->nodes[AST_PARAM_CHILD_TYPE_WORD]->node_type_specific.type_node.type.word]);
        //map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        ir_out(file, " %%arg_%s", node->nodes[AST_PARAM_CHILD_ID]->node_type_specific.id.name);
        return EX_STR_EMPTY;
        break;
    }
    case AST_IDENTIFIER:
    {
        ex_str_t ex_s = get_tmp_rg();
        map_value_t search_res = list_wide_search(node->map_list, node->node_type_specific.id.name);
        ir_out(file, "%s = load %s, ptr %s", ex_s.data, t_word_to_ir[search_res.tuple.type.word], search_res.unique_name.data);
        ir_out_nl(file);
        return ex_s;
        break;
    }
    case AST_BLOCK:
    {
        for (size_t i = 0; i < node->node_count; ++i){
            ex_str_d_free(
                gen_ir(file, node->nodes[i])
            );
        }
        return EX_STR_EMPTY;
        break;
    }
    case AST_VAR_DECL:
    {
        ex_str_t expr_reg = gen_ir(file, node->nodes[AST_VAR_DECL_CHILD_EXPRESSION]);

        map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);

        type_t type = node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type;
        ir_out_line(file, "%s = alloca %s", mv.unique_name.data, t_word_to_ir[type.word]);
        ir_out_comment(file, "declaring variable: %s %s", t_word_str_name[type.word], node->nodes[AST_VAR_DECL_CHILD_ID]->node_type_specific.id.name);
        ir_out_line(file, "store %s %s, ptr %s", t_word_to_ir[node->nodes[AST_VAR_DECL_CHILD_TYPE]->node_type_specific.type_node.type.word], expr_reg.data, mv.unique_name.data);

        ex_str_d_free(expr_reg);

        return EX_STR_EMPTY;
        break;
    }
    case AST_LITERAL:
    {
        ex_str_t ex_s = ex_str_create();
        char val[50];
        sprintf(val, "%lli", node->node_type_specific.lit.literal_value.int_value);
        ex_str_add(&ex_s, val);

        return ex_s;
        break;
    }
    case AST_BINARY_OP:
    {
        ex_str_t rg = get_tmp_rg();
        ex_str_t left = gen_ir(file, node->nodes[AST_BINARY_OP_CHILD_LEFT]);
        ex_str_t right = gen_ir(file, node->nodes[AST_BINARY_OP_CHILD_RIGHT]);

        bool is_sign = is_signed(node->nodes[AST_BINARY_OP_CHILD_LEFT]->result_expression_type.word);
        ir_out(file, "%s = %s %s %s, %s", rg.data, bin_op_to_ir(node->node_type_specific.binary_op.op, is_sign).data, t_word_to_ir[node->nodes[AST_BINARY_OP_CHILD_LEFT]->result_expression_type.word], left.data, right.data);
        ir_out_nl(file);
        
        ex_str_d_free(left);
        ex_str_d_free(right);

        return rg;
        break;
    }
    case AST_RETURN_STATEMENT:
    {
        ex_str_t e = gen_ir(file, node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR]);
        ir_out_line(file, "ret %s %s", t_word_to_ir[node->nodes[AST_RETURN_STATEMENT_CHILD_EXPR]->result_expression_type.word], e.data);

        ex_str_d_free(e);
        return EX_STR_EMPTY;
        break;
    }
    case AST_IF_STATEMENT:
    {
        ex_str_t cond = gen_ir(file, node->nodes[AST_IF_STATEMENT_CHILD_CONDITION_EXPRESSION]);
        ir_out_comment(file, "if statement condition");

        ex_str_t then_label = get_unique_label();
        ex_str_t else_label = get_unique_label();
        ex_str_t merge_label = get_unique_label();

        ir_out_line(file, "br i1 %s, label %%%s, label %%%s", cond.data, then_label.data, else_label.data);
        ir_out_comment(file, "if statement jump");
        

        ir_out_no_indent_line(file, "%s:", then_label.data);
        ir_out_comment(file, "if statement main body");
        gen_ir_voided(file, node->nodes[AST_IF_STATEMENT_CHILD_BODY_STATEMENT]);
        ir_out_line(file, "br label %%%s", merge_label.data);
        

        ir_out_no_indent_line(file, "%s:", else_label.data);
        ir_out_comment(file, "if statement else body");
        if (node->node_type_specific.if_statement.has_else){
            gen_ir_voided(file, node->nodes[AST_IF_STATEMENT_CHILD_ELSE_STATEMENT]);
        }
        ir_out_line(file, "br label %%%s", merge_label.data);

        ir_out_no_indent_line(file, "%s:", merge_label.data);
        ir_out_comment(file, "if statement merge");

        ex_str_d_free(cond);
        ex_str_d_free(then_label);
        ex_str_d_free(else_label);
        ex_str_d_free(merge_label);

        return EX_STR_EMPTY;
        break;
    }
    case AST_VALUE_ASSIGN:
    {
        ex_str_t expr_reg = gen_ir(file, node->nodes[AST_VALUE_ASSIGN_CHILD_EXPRESSION]);
        map_value_t mv = list_wide_search(node->map_list, node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

        if (map_is_no_value(mv)){ print_located_error_msg(node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->text_location, UNEXPECTED_ERROR_HEADLINE, "CANNOT BE FOUND"); }

        ir_out_line(file, "store %s %s, ptr %s", t_word_to_ir[mv.tuple.type.word], expr_reg.data, mv.unique_name.data);
        ir_out_comment(file, "assign value to variable: %s", node->nodes[AST_VALUE_ASSIGN_CHILD_ID]->node_type_specific.id.name);

        ex_str_d_free(expr_reg);

        return EX_STR_EMPTY;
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

        if (mv.tuple.next->type.word != T_VOID){
            ir_out(file, "%s = ", res_reg.data);
        }
        else{
            ex_str_add(&res_reg, "->VOID_CALL_HAS_NO_RETURN->THIS_REGISTER_SHOULD_NEVER_BE_USED");
        }
        ir_out(file, "call %s @%s(", t_word_to_ir[mv.tuple.next->type.word], node->nodes[AST_FUNCTION_CALL_CHILD_ID]->node_type_specific.id.name);
        for (size_t i = 0; i < pack->node_count; ++i){
            ir_out_no_indent(file, "%s %s", t_word_to_ir[pack->nodes[i]->result_expression_type.word], ((ex_str_t*)(current->payload))->data);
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
        if (node->node_type_specific.unary.unary_type == UN_BRACKETS){
            return gen_ir(file, node->nodes[0]);
        }
        else if (node->node_type_specific.unary.unary_type == UN_VALUE_NEGATION){
            ex_str_t rg = gen_ir(file, node->nodes[0]);
            ex_str_t out_rg = get_tmp_rg();
            ir_out(file, "%s = mul %s, %s -1", out_rg.data, t_word_to_ir[node->nodes[0]->result_expression_type.word], rg.data);
            return out_rg;
        }
        else if (node->node_type_specific.unary.unary_type == UN_LOGICAL_NEGATION){
            ex_str_t rg = gen_ir(file, node->nodes[0]);
            ex_str_t out_rg = get_tmp_rg();
            ir_out(file, "%s = icmp eq %s %s, 0", out_rg.data, t_word_to_ir[node->nodes[0]->result_expression_type.word], rg.data);
            return out_rg;
        }
        else if (node->node_type_specific.unary.unary_type == UN_ADDRESS_OF){
            //ex_str_t ex_s = get_tmp_rg();
            map_value_t search_res = list_wide_search(node->map_list, node->nodes[0]->node_type_specific.id.name);
            //ir_out(file, "%s = load %s, ptr %s", ex_s.data, t_word_to_ir[search_res.tuple.type.word], search_res.unique_name.data);
            return search_res.unique_name;
        }
        else if (node->node_type_specific.unary.unary_type == UN_DEREFERNECE){

            ex_str_t ex_s = get_tmp_rg();
            ex_str_t rg = gen_ir(file, node->nodes[0]);

            ir_out_line(file, "%s = load %s, ptr %s", ex_s.data, t_word_to_ir[node->nodes[0]->result_expression_type.ptr_target->word], rg.data);

            return ex_s;
        }

        break;
    }
    case AST_AS_NODE:
    {
        ex_str_t source_rg = gen_ir(file, node->nodes[AST_AS_NODE_CHILD_INNER_PRIMARY]);
        type_t source_type = node->nodes[AST_AS_NODE_CHILD_INNER_PRIMARY]->result_expression_type;
        type_t desired_type = node->nodes[AST_AS_NODE_CHILD_RESULT_TYPE]->node_type_specific.type_node.type;

        ex_str_t out_rg = gen_conversion_ir(file, source_type, source_rg, desired_type);
        return out_rg;
        break;
    }
    case AST_BREAK_NODE:
    {
        ex_str_t s = ex_str_create();

        ex_str_add(&s, node->node_type_specific.break_node.loop_unique_name.data);
        
        ex_str_add(&s, "_end");
        
        ir_out_line(file, "br label %%%s", s.data);
        
        return EX_STR_EMPTY;
        break;
    }
    case AST_WHILE_STATEMENT:
    {
        ex_str_t while_condition_label = ex_str_create();
        ex_str_add(&while_condition_label, node->node_type_specific.loop.unique_name.data);
        ex_str_add(&while_condition_label, "_condition");

        ex_str_t while_body_label = ex_str_create();
        ex_str_add(&while_body_label, node->node_type_specific.loop.unique_name.data);
        ex_str_add(&while_body_label, "_body");

        ex_str_t while_end_label = ex_str_create();
        ex_str_add(&while_end_label, node->node_type_specific.loop.unique_name.data);
        ex_str_add(&while_end_label, "_end");

        ir_out_line(file, "br label %%%s", while_condition_label.data);

        ir_out_comment(file, "llvm block cannot fall trough");

        ir_out_no_indent_line(file, "%s:", while_condition_label.data);
        ir_out_comment(file, "while condition start");
        

        ex_str_t cond = gen_ir(file, node->nodes[AST_WHILE_STATEMENT_CHILD_CONDITION_EXPRESSION]);
        ir_out_comment(file, "while condition");

        ir_out_line(file, "br i1 %s, label %%%s, label %%%s", cond.data, while_body_label.data, while_end_label.data);
        ir_out_comment(file, "while condition jump");

        ir_out_no_indent_line(file, "%s:", while_body_label.data);
        ir_out_comment(file, "while body");

        gen_ir_voided(file, node->nodes[AST_WHILE_STATEMENT_CHILD_BODY_STATEMENT]);
        
        ir_out_line(file, "br label %%%s", while_condition_label.data);

        ir_out_comment(file, "returning back to while condition");

        ir_out_no_indent_line(file, "%s:", while_end_label.data);

        return EX_STR_EMPTY;
    }
    default:
        print_located_error_msg(node->text_location, UNEXPECTED_ERROR_HEADLINE, "IR node type without handeler: %s", node_type_str_names[node->type]);
        return EX_STR_EMPTY;
        break;
    }

    print_located_error_msg(node->text_location, UNEXPECTED_ERROR_HEADLINE, "IR gen node case: %s exited without returning", node_type_str_names[node->type]);

    return EX_STR_EMPTY;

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