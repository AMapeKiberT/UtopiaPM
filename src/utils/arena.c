#include "arena.h"
#include <stdlib.h>
#include <string.h>

Arena *arena_new(size_t cap) {
    Arena *a = malloc(sizeof(Arena));
    if (!a) return nullptr;
    a->buf = malloc(cap);
    if (!a->buf) { free(a); return nullptr; }
    a->pos = 0;
    a->cap = cap;
    return a;
}

void *arena_alloc(Arena *a, size_t size) {
    /* align to 8 bytes */
    size = (size + 7) & ~(size_t)7;
    if (a->pos + size > a->cap) {
        /* grow x2 */
        size_t new_cap = a->cap * 2;
        if (new_cap < a->pos + size) new_cap = a->pos + size + 4096;
        char *new_buf = realloc(a->buf, new_cap);
        if (!new_buf) return nullptr;
        a->buf = new_buf;
        a->cap = new_cap;
    }
    void *ptr = a->buf + a->pos;
    a->pos += size;
    return ptr;
}

char *arena_strdup(Arena *a, const char *str) {
    if (!str) return nullptr;
    size_t len = strlen(str) + 1;
    char *dst = arena_alloc(a, len);
    if (!dst) return nullptr;
    memcpy(dst, str, len);
    return dst;
}

void arena_free(Arena *a) {
    if (!a) return;
    free(a->buf);
    free(a);
}
