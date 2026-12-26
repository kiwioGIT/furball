#ifndef FURBALL_HASHMAP
#define FURBALL_HASHMAP

#include <stdio.h>
#include <stdbool.h>
#include <string.h>
#include <stdlib.h>
#include <unistd.h>

#include "lexer.h"

typedef struct ex_str {
    char* data;
    size_t allocated_size;
    size_t length;
} ex_str_t;



typedef struct type_tuple {
    type_t type;
    struct type_tuple* next;
} type_tuple_t;

typedef struct map_value {
    type_tuple_t tuple;
    ex_str_t unique_name;
} map_value_t;

typedef struct hashMap {

    // Current number of elements in hashMap
    // and capacity of hashMap
    int numOfElements, capacity;

    // hold base address array of linked list
    struct node** arr;
} hashmap_t;

#define MAP_NO_VALUE (map_value_t){.tuple.type.word = T_ERROR, .tuple.next = NULL}
#define EX_STR_EMPTY (ex_str_t){.allocated_size = 0, .data = NULL, .length = 0}

ex_str_t ex_str_create(void);
void ex_str_p_free(ex_str_t* s);
void ex_str_put(ex_str_t* str, char c);
void ex_str_add(ex_str_t* ex_str, const char* str);
void ex_str_d_free(ex_str_t e_s);


bool map_is_no_value(map_value_t mv);
void map_insert(struct hashMap* mp, char* key, map_value_t value);
void map_delete (struct hashMap* mp, char* key);
map_value_t map_search(struct hashMap* mp, char* key);

void initializeHashMap(struct hashMap* mp);

type_tuple_t type_tuple_single(type_t type);
void type_tuple_append(type_tuple_t* tuple, type_t type);
void ex_str_addf(ex_str_t* ex_str,  const char* format, ...);

#endif
