#ifndef UPM_ARENA_H
#define UPM_ARENA_H

#include <stddef.h>

typedef struct Arena {
    char   *buf;
    size_t  pos;
    size_t  cap;
} Arena;

Arena *arena_new(size_t cap);
void  *arena_alloc(Arena *a, size_t size);
char  *arena_strdup(Arena *a, const char *str);
void   arena_free(Arena *a);

#endif /* UPM_ARENA_H */
