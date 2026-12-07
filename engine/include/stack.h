/* stack.h - LIFO stack of ints (DSA #6). Used to turn Dijkstra's parent chain
 * (end -> start) into a forward route (start -> end) by popping. */
#ifndef STACK_H
#define STACK_H

typedef struct { int *a; int top, cap; } Stack;

Stack *stack_create(int cap);
void   stack_destroy(Stack *s);
int    stack_push(Stack *s, int v);   /* 0 ok, -1 fail  */
int    stack_pop(Stack *s, int *v);   /* 0 ok, -1 empty */
int    stack_peek(const Stack *s, int *v);
int    stack_size(const Stack *s);
int    stack_is_empty(const Stack *s);

#endif
