#ifndef FURBALL_GENERAL
#define FURBALL_GENERAL

#include <stddef.h> 

struct trash;
typedef struct trash TRASH;

TRASH* trash_create();
void trash_empty(TRASH* t);
void trash_q(TRASH* t, void* ptr);
void trash_destroy(TRASH* t);

void* trashalloc(TRASH* t, size_t size);

#endif