#ifndef FURBALL_GENERAL
#define FURBALL_GENERAL
#include "trash.h"

#include <stdbool.h>

typedef enum type_word_type {
    T_ERROR,

    T_UNKNOWN_NUMERIC,

    T_VOID,

    T_BOOL,

    T_CHAR,

    T_I8,
    T_I16,
    T_I32,
    T_I64,

    T_UI8,
    T_UI16,
    T_UI32,
    T_UI64,
    
    T_F32,
    T_F64,

    T_FUNCTION,
    T_PTR,

    _TYPE_WORD_COUNT
} type_word_type_t;

static const int UNSIGNED_TYPE_WORDS[] = {T_UI8, T_UI16, T_UI32, T_UI64};

static const int UNSIGNED_TYPE_WORDS_COUNT = sizeof(UNSIGNED_TYPE_WORDS) / sizeof(UNSIGNED_TYPE_WORDS[0]);

typedef struct type{
    type_word_type_t word;
    struct type* ptr_target;
    bool is_mutable;
    bool nullable;
} type_t;

inline type_t type_empty(){
    return (type_t){.word = T_ERROR, .ptr_target = NULL, .nullable = false, .is_mutable = false};
}

inline type_t type_simple(type_word_type_t word){
    type_t r = type_empty();
    r.word = word;
    return r;
}

inline bool is_type_equal(type_t t1, type_t t2){
    return 
    t1.word == t2.word &&
    t1.is_mutable == t2.is_mutable &&
    t1.nullable == t2.nullable; 
}

inline bool is_in(int value, const int* arr, const size_t arr_size){
    for (size_t i = 0; i < arr_size; ++i){
        if (arr[i] == value){
            return true;
        }
    }
    return false;
}

#endif