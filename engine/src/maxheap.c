/* maxheap.c - max-heap of pending incidents. Same shape as the min-heap, comparison reversed. */
#include "maxheap.h"
#include <stdlib.h>

/* true if x should be served BEFORE y */
static int better(PQItem x, PQItem y) {
    if (x.priority != y.priority) return x.priority > y.priority;
    if (x.created_at != y.created_at) return x.created_at < y.created_at;   /* earlier first */
    return x.id < y.id;                                                      /* deterministic */
}

MaxHeap *maxheap_create(int cap) {
    MaxHeap *h = calloc(1, sizeof *h);
    if (!h) return NULL;
    if (cap < 8) cap = 8;
    h->a = malloc((size_t)cap * sizeof(PQItem));
    if (!h->a) { free(h); return NULL; }
    h->cap = cap;
    return h;
}
void maxheap_destroy(MaxHeap *h) { if (h) { free(h->a); free(h); } }
int  maxheap_size(const MaxHeap *h) { return h->size; }
void maxheap_clear(MaxHeap *h) { h->size = 0; }
const PQItem *maxheap_at(const MaxHeap *h, int i) { return (i >= 0 && i < h->size) ? &h->a[i] : NULL; }

int maxheap_insert(MaxHeap *h, PQItem it) {
    if (h->size == h->cap) {
        PQItem *na = realloc(h->a, (size_t)h->cap * 2 * sizeof(PQItem));
        if (!na) return -1;
        h->a = na; h->cap *= 2;
    }
    int i = h->size++;
    while (i > 0) {
        int p = (i - 1) / 2;
        if (!better(it, h->a[p])) break;
        h->a[i] = h->a[p]; i = p;
    }
    h->a[i] = it;
    return 0;
}

int maxheap_peek(const MaxHeap *h, PQItem *out) {
    if (h->size == 0) return -1;
    *out = h->a[0];
    return 0;
}

void maxheap_heapify(MaxHeap *h, int i) {
    for (;;) {
        int l = 2 * i + 1, r = l + 1, m = i;
        if (l < h->size && better(h->a[l], h->a[m])) m = l;
        if (r < h->size && better(h->a[r], h->a[m])) m = r;
        if (m == i) return;
        PQItem t = h->a[i]; h->a[i] = h->a[m]; h->a[m] = t;
        i = m;
    }
}

int maxheap_extract(MaxHeap *h, PQItem *out) {
    if (h->size == 0) return -1;
    *out = h->a[0];
    h->a[0] = h->a[--h->size];
    if (h->size > 0) maxheap_heapify(h, 0);
    return 0;
}
