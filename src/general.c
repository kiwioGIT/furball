#include "general.h"
#include "lexer.h"


struct trash {
    gen_list_t* global_trash_list;
};

static void trash_init(struct trash* t){
    if (t == NULL){return; }
    t->global_trash_list = gen_list_create();
}

struct trash* trash_create(){
    struct trash* t = (struct trash*)malloc(sizeof(struct trash));
    trash_init(t);
    return t;
}



void trash_q(struct trash* t, void* ptr){
    if (t == NULL){return; }
    gen_list_append(t->global_trash_list, ptr);
}

void trash_empty(struct trash* t){
    if (t == NULL){return; }
    gen_list_free_payloads(t->global_trash_list);
    gen_list_free(t->global_trash_list);
    trash_init(t);
}

void trash_destroy(TRASH* t){
    if (t == NULL){return; }
    gen_list_free_payloads(t->global_trash_list);
    gen_list_free(t->global_trash_list);
    free(t);
}

void* trashalloc(TRASH* t, size_t size){
    if (t == NULL){return NULL; }
    void* out = malloc(size);
    trash_q(t, out);
    return out;
}