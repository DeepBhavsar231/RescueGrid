/* minheap.c - array-based binary min-heap. Parent of i is (i-1)/2, children 2i+1 and 2i+2. */
#include "minheap.h"
#include <stdlib.h>
#include <string.h>

static int less(HeapItem x, HeapItem y) {
    if (x.key != y.key) return x.key < y.key;
    return x.tie < y.tie;
}

MinHeap *minheap_create(int cap) {
    MinHeap *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    if (cap < 8) cap = 8;
    h->a = malloc((size_t)cap * sizeof(HeapItem));
    if (!h->a) { free(h); return NULL; }
    h->cap = cap;
    return h;
}
void minheap_destroy(MinHeap *h) { if (h) { free(h->a); free(h); } }
int  minheap_size(const MinHeap *h) { return h->size; }
void minheap_clear(MinHeap *h) { h->size = 0; }

int minheap_insert(MinHeap *h, double key, long long tie, int value) {
    if (h->size == h->cap) {
        HeapItem *na = realloc(h->a, (size_t)h->cap * 2 * sizeof(HeapItem));
        if (!na) return -1;
        h->a = na; h->cap *= 2;
    }
    int i = h->size++;
    HeapItem it = { key, tie, value };
    while (i > 0) {                       /* sift-up */
        int p = (i - 1) / 2;
        if (!less(it, h->a[p])) break;
        h->a[i] = h->a[p]; i = p;
    }
    h->a[i] = it;
    return 0;
}

int minheap_peek(const MinHeap *h, HeapItem *out) {
    if (h->size == 0) return -1;
    *out = h->a[0];
    return 0;
}

void minheap_heapify(MinHeap *h, int i) {          /* sift-down */
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < h->size && less(h->a[l], h->a[m])) m = l;
        if (r < h->size && less(h->a[r], h->a[m])) m = r;
        if (m == i) return;
        HeapItem t = h->a[i]; h->a[i] = h->a[m]; h->a[m] = t;
        i = m;
    }
}

int minheap_extract(MinHeap *h, HeapItem *out) {
    if (h->size == 0) return -1;
    *out = h->a[0];
    h->a[0] = h->a[--h->size];
    if (h->size > 0) minheap_heapify(h, 0);
    return 0;
}

void minheap_build(MinHeap *h, const HeapItem *items, int n) {
    while (h->cap < n) {
        HeapItem *na = realloc(h->a, (size_t)h->cap * 2 * sizeof(HeapItem));
        if (!na) return;
        h->a = na; h->cap *= 2;
    }
    memcpy(h->a, items, (size_t)n * sizeof(HeapItem));
    h->size = n;
    for (int i = n / 2 - 1; i >= 0; i--) minheap_heapify(h, i);   /* bottom-up O(n) */
}
