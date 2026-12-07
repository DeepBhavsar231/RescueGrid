/* stack.c - dynamic array stack; top = number of items. */
#include "stack.h"
#include <stdlib.h>

Stack *stack_create(int cap) {
    Stack *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    if (cap < 8) cap = 8;
    s->a = malloc((size_t)cap * sizeof(int));
    if (!s->a) { free(s); return NULL; }
    s->cap = cap;
    return s;
}
void stack_destroy(Stack *s) { if (s) { free(s->a); free(s); } }
int  stack_size(const Stack *s) { return s->top; }
int  stack_is_empty(const Stack *s) { return s->top == 0; }
int  stack_push(Stack *s, int v) {
    if (s->top == s->cap) {
        int *na = realloc(s->a, (size_t)s->cap * 2 * sizeof(int));
        if (!na) return -1;
        s->a = na; s->cap *= 2;
    }
    s->a[s->top++] = v;
    return 0;
}
int stack_pop(Stack *s, int *v)  { if (!s->top) return -1; *v = s->a[--s->top]; return 0; }
int stack_peek(const Stack *s, int *v) { if (!s->top) return -1; *v = s->a[s->top - 1]; return 0; }
