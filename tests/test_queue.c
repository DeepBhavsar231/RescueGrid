#include <assert.h>
#include <stdio.h>
#include "circular_queue.h"

int main(void) {
    int v[10]; for (int i = 0; i < 10; i++) v[i] = i;
    void *p;
    assert(cq_create(0) == NULL);
    CircularQueue *q = cq_create(4);
    assert(cq_is_empty(q) && !cq_is_full(q) && cq_dequeue(q, &p) == -1);          /* underflow */
    for (int i = 0; i < 4; i++) assert(cq_enqueue(q, &v[i]) == 0);
    assert(cq_is_full(q) && cq_count(q) == 4 && cq_enqueue(q, &v[9]) == -1);      /* overflow */
    assert(cq_front_index(q) == 0 && cq_rear_index(q) == 0);                      /* full: front == rear */
    assert(cq_dequeue(q, &p) == 0 && p == &v[0]);
    assert(cq_dequeue(q, &p) == 0 && p == &v[1]);
    assert(cq_front_index(q) == 2 && cq_rear_index(q) == 0 && cq_count(q) == 2);
    assert(cq_enqueue(q, &v[4]) == 0 && cq_enqueue(q, &v[5]) == 0);               /* rear wraps past the end */
    assert(cq_rear_index(q) == 2 && cq_is_full(q));
    int expect[4] = {2, 3, 4, 5};
    for (int i = 0; i < 4; i++) { assert(cq_dequeue(q, &p) == 0 && *(int *)p == expect[i]); }
    assert(cq_is_empty(q) && cq_front_index(q) == 2 && cq_rear_index(q) == 2);    /* empty: front == rear too */
    for (int round = 0; round < 50; round++) {                                    /* many wraparounds */
        assert(cq_enqueue(q, &v[round % 10]) == 0);
        assert(cq_dequeue(q, &p) == 0 && p == &v[round % 10]);
    }
    cq_destroy(q);
    puts("test_queue OK");
    return 0;
}
