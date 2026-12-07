#include <assert.h>
#include <stdio.h>
#include "stack.h"

int main(void) {
    Stack *s = stack_create(2);
    int v;
    assert(stack_is_empty(s) && stack_pop(s, &v) == -1 && stack_peek(s, &v) == -1);
    for (int i = 0; i < 100; i++) assert(stack_push(s, i) == 0);   /* growth */
    assert(stack_size(s) == 100 && stack_peek(s, &v) == 0 && v == 99);
    for (int i = 99; i >= 0; i--) { assert(stack_pop(s, &v) == 0 && v == i); }   /* LIFO */
    assert(stack_is_empty(s));
    stack_destroy(s);
    puts("test_stack OK");
    return 0;
}
