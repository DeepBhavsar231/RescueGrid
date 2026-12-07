/* maxheap.h - Binary max-heap priority queue (DSA #4) for pending incidents.
 * Highest priority first. Ties: earlier created_at, then smaller id. */
#ifndef MAXHEAP_H
#define MAXHEAP_H

typedef struct { double priority; double created_at; int id; } PQItem;
typedef struct { PQItem *a; int size, cap; } MaxHeap;

MaxHeap *maxheap_create(int cap);
void     maxheap_destroy(MaxHeap *h);
int      maxheap_insert(MaxHeap *h, PQItem it);      /* also used to re-insert blocked incidents */
int      maxheap_peek(const MaxHeap *h, PQItem *out);
int      maxheap_extract(MaxHeap *h, PQItem *out);
void     maxheap_heapify(MaxHeap *h, int i);
int      maxheap_size(const MaxHeap *h);
const PQItem *maxheap_at(const MaxHeap *h, int i);   /* read-only view of tree array (for the visualiser) */
void     maxheap_clear(MaxHeap *h);

#endif
