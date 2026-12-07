#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "minheap.h"
#include "maxheap.h"

static void test_min(void) {
    MinHeap *h = minheap_create(2);                     /* forces growth */
    HeapItem it;
    assert(minheap_extract(h, &it) == -1 && minheap_peek(h, &it) == -1);
    srand(1);
    double keys[500];
    for (int i = 0; i < 500; i++) { keys[i] = rand() % 100; assert(minheap_insert(h, keys[i], i, i) == 0); }
    double prev = -1; long long prev_tie = -1;
    for (int i = 0; i < 500; i++) {
        assert(minheap_peek(h, &it) == 0);
        HeapItem ex; assert(minheap_extract(h, &ex) == 0 && ex.key == it.key && ex.tie == it.tie);
        assert(ex.key > prev || (ex.key == prev && ex.tie > prev_tie));   /* sorted by (key, tie) */
        assert(keys[ex.value] == ex.key);
        prev = ex.key; prev_tie = ex.tie;
    }
    assert(minheap_size(h) == 0);
    /* equal times: insertion sequence decides */
    minheap_insert(h, 5.0, 3, 30); minheap_insert(h, 5.0, 1, 10); minheap_insert(h, 5.0, 2, 20);
    minheap_extract(h, &it); assert(it.value == 10);
    minheap_extract(h, &it); assert(it.value == 20);
    /* O(n) build */
    HeapItem arr[6] = {{9,0,9},{3,1,3},{7,2,7},{1,3,1},{8,4,8},{2,5,2}};
    minheap_clear(h); minheap_build(h, arr, 6);
    int expect[6] = {1,2,3,7,8,9};
    for (int i = 0; i < 6; i++) { minheap_extract(h, &it); assert(it.value == expect[i]); }
    minheap_destroy(h);
}

static void test_max(void) {
    MaxHeap *h = maxheap_create(2);
    PQItem it;
    assert(maxheap_extract(h, &it) == -1);
    maxheap_insert(h, (PQItem){50.0, 10.0, 1});
    maxheap_insert(h, (PQItem){80.0, 20.0, 2});
    maxheap_insert(h, (PQItem){80.0, 15.0, 3});   /* same priority, earlier -> before #2 */
    maxheap_insert(h, (PQItem){80.0, 15.0, 0});   /* same priority and time -> smaller id first */
    maxheap_insert(h, (PQItem){10.0, 1.0, 9});
    assert(maxheap_peek(h, &it) == 0 && it.id == 0);
    int order[5] = {0, 3, 2, 1, 9};
    for (int i = 0; i < 5; i++) { assert(maxheap_extract(h, &it) == 0); assert(it.id == order[i]); }
    assert(maxheap_size(h) == 0);

    /* re-insertion of a blocked incident keeps heap order */
    maxheap_insert(h, (PQItem){70, 5, 1}); maxheap_insert(h, (PQItem){60, 6, 2});
    maxheap_extract(h, &it); assert(it.id == 1);
    maxheap_insert(h, it);                       /* blocked: put back */
    maxheap_extract(h, &it); assert(it.id == 1);

    /* stress: output must be non-increasing in priority */
    maxheap_clear(h);
    srand(3);
    for (int i = 0; i < 1000; i++) maxheap_insert(h, (PQItem){rand() % 101, rand() % 120, i});
    double prev = 1e9;
    while (maxheap_extract(h, &it) == 0) { assert(it.priority <= prev); prev = it.priority; }
    maxheap_destroy(h);
}

int main(void) { test_min(); test_max(); puts("test_heap OK"); return 0; }
