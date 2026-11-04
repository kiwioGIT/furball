#include <stdio.h>

typedef enum {
    TOKEN_TYPE_ID,
    TOKEN_TYPE_ADD,
    TOKEN_TYPE_MULL
} token_type;

typedef union {
    int i;
    float f;
} token_value_type;

typedef struct token {
    token_type type;
    token_value_type value;
} token_t;

typedef struct token_page {
    token_t* tokens;
    int size;
} token_page_t;



typedef enum {
    LEXER_STATE_NOTHING,
    LEXER_STATE_INT_VALUE,
    LEXER_STATE_FLOAT_VALUE,
    LEXER_STATE_NAME
} lexer_state;



lexer_state lexer_state_nothing(char ch){
    if (ch >= '0' && ch <= '9'){
        return LEXER_STATE_INT_VALUE;
    }
    else if ((ch >= 'A' && ch <= 'Z') || (ch >= 'a' && ch <= 'z') || ch == '_' || ch == '-'){
        return LEXER_STATE_NAME;
    }
}


token_page_t tokenize(char* i_str){

    lexer_state state = LEXER_STATE_NOTHING;

    char tk[32] = {0};

    while(*i_str){
        switch (state)
        {
        case LEXER_STATE_NOTHING:
            
            
            break;
        
        case LEXER_STATE_INT_VALUE:
            break;
        
        default:
            break;
        }
        i_str++;
    }
}

int main(char** args){

}