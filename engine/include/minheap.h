/* minheap.h - Binary min-heap (DSA #3). Smallest key is on top.
 * Ordering: key, then tie (so equal-time events are deterministic).
 * Used by Dijkstra (key = distance, value = node) and the event queue
 * (key = time, tie = sequence number, value = event index). */
#ifndef MINHEAP_H
#define MINHEAP_H

typedef struct { double key; long long tie; int value; } HeapItem;
typedef struct { HeapItem *a; int size, cap; } MinHeap;

MinHeap *minheap_create(int cap);
void     minheap_destroy(MinHeap *h);
int      minheap_insert(MinHeap *h, double key, long long tie, int value); /* 0 ok, -1 fail */
int      minheap_peek(const MinHeap *h, HeapItem *out);                    /* 0 ok, -1 empty */
int      minheap_extract(MinHeap *h, HeapItem *out);                       /* 0 ok, -1 empty */
void     minheap_heapify(MinHeap *h, int i);                               /* sift-down at i */
void     minheap_build(MinHeap *h, const HeapItem *items, int n);          /* O(n) build     */
int      minheap_size(const MinHeap *h);
void     minheap_clear(MinHeap *h);

#endif
