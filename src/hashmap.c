#include "hashmap.h"
#include <stdarg.h>

ex_str_t ex_str_create(void){
    ex_str_t s;
    s.allocated_size = 0;
    s.data = NULL;
    s.length = 0;
    return s;
}

void ex_str_p_free(ex_str_t* s){
    free(s->data);
    free(s);
}

void ex_str_d_free(ex_str_t e_s){
    if (e_s.data != NULL){
        free(e_s.data);
    }
}

void ex_str_put(ex_str_t* str, char c){
    if (str->length + 1 > str->allocated_size){
        str->allocated_size = str->allocated_size * 2 + 1;
        char* new_data = (char*)calloc(str->allocated_size, sizeof(char));
        memcpy(new_data, str->data, str->length);
        free(str->data);
        str->data = new_data;
    }
    str->data[str->length] = c;
    str->length++;
}

void ex_str_add(ex_str_t* ex_str,  const char* str){
    while (*str){
        ex_str_put(ex_str, *str);
        ++str;
    }
}

void ex_str_addf(ex_str_t* ex_str,  const char* format, ...){
    char str[200] = {0};
    va_list args;
    va_start(args, format);
    vsprintf(str, format, args);
    va_end(args);

    ex_str_add(ex_str, str);
}


type_tuple_t type_tuple_single(type_t type){
    return (type_tuple_t){.type = type, .next = NULL};
}

void type_tuple_append(type_tuple_t* tuple, type_t type){
    while (tuple->next != NULL){
        tuple = tuple->next;
    }
    type_tuple_t* new_end = (type_tuple_t*)malloc(sizeof(type_tuple_t));
    new_end->type = type;
    new_end->next = NULL;
    tuple->next = new_end;
}



bool map_is_no_value(map_value_t mv){
    return mv.tuple.type.word == T_ERROR;
}


// Linked List node
struct node {

    // key is string
    char* key;

    // value is also string
    map_value_t value;
    struct node* next;
};

// like constructor
void setNode(struct node* node, char* key, map_value_t value)
{
    node->key = key;
    node->value = value;
    node->next = NULL;
    return;
};



// like constructor
void initializeHashMap(struct hashMap* mp)
{

    // Default capacity in this case
    mp->capacity = 100;
    mp->numOfElements = 0;

    // array of size = 1
    mp->arr = (struct node**)calloc(mp->capacity, sizeof(struct node*));
    return;
}

int hashFunction(struct hashMap* mp, char* key)
{
    int bucketIndex;
    int sum = 0, factor = 31;
    for (int i = 0; i < strlen(key); i++) {

        // sum = sum + (ascii value of
        // char * (primeNumber ^ x))...
        // where x = 1, 2, 3....n
        sum = ((sum % mp->capacity)
               + (((int)key[i]) * factor) % mp->capacity)
              % mp->capacity;

        // factor = factor * prime
        // number....(prime
        // number) ^ x
        factor = ((factor % __INT16_MAX__)
                  * (31 % __INT16_MAX__))
                 % __INT16_MAX__;
    }

    bucketIndex = sum;
    return bucketIndex;
}

void map_insert(struct hashMap* mp, char* key, map_value_t value)
{

    // Getting bucket index for the given
    // key - value pair
    int bucketIndex = hashFunction(mp, key);
    struct node* newNode = (struct node*)malloc(

        // Creating a new node
        sizeof(struct node));

    // Setting value of node
    setNode(newNode, key, value);

    // Bucket index is empty....no collision
    if (mp->arr[bucketIndex] == NULL) {
        mp->arr[bucketIndex] = newNode;
    }

    // Collision
    else {

        // Adding newNode at the head of
        // linked list which is present
        // at bucket index....insertion at
        // head in linked list
        newNode->next = mp->arr[bucketIndex];
        mp->arr[bucketIndex] = newNode;
    }
    return;
}

void map_delete (struct hashMap* mp, char* key)
{

    // Getting bucket index for the
    // given key
    int bucketIndex = hashFunction(mp, key);

    struct node* prevNode = NULL;

    // Points to the head of
    // linked list present at
    // bucket index
    struct node* currNode = mp->arr[bucketIndex];

    while (currNode != NULL) {

        // Key is matched at delete this
        // node from linked list
        if (strcmp(key, currNode->key) == 0) {

            // Head node
            // deletion
            if (currNode == mp->arr[bucketIndex]) {
                mp->arr[bucketIndex] = currNode->next;
            }

            // Last node or middle node
            else {
                prevNode->next = currNode->next;
            }
            free(currNode);
            break;
        }
        prevNode = currNode;
        currNode = currNode->next;
    }
    return;
}

map_value_t map_search(struct hashMap* mp, char* key)
{

    // Getting the bucket index
    // for the given key
    int bucketIndex = hashFunction(mp, key);

    // Head of the linked list
    // present at bucket index
    struct node* bucketHead = mp->arr[bucketIndex];
    while (bucketHead != NULL) {

        // Key is found in the hashMap
        if (strcmp(bucketHead->key, key) == 0) {
            return bucketHead->value;
        }
        bucketHead = bucketHead->next;
    }

    // If no key found in the hashMap
    // equal to the given key
    return (map_value_t){.tuple.type =  T_ERROR, .tuple.next = NULL};
}
