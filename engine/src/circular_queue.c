/* circular_queue.c - ring buffer. rear = (rear+1) % cap gives the wraparound. */
#include "circular_queue.h"
#include <stdlib.h>

CircularQueue *cq_create(int cap) {
    if (cap <= 0) return NULL;
    CircularQueue *q = calloc(1, sizeof *q);
    if (!q) return NULL;
    q->buf = calloc((size_t)cap, sizeof(void *));
    if (!q->buf) { free(q); return NULL; }
    q->cap = cap;
    return q;
}
void cq_destroy(CircularQueue *q) { if (q) { free(q->buf); free(q); } }
int  cq_is_full(const CircularQueue *q)  { return q->count == q->cap; }
int  cq_is_empty(const CircularQueue *q) { return q->count == 0; }
int  cq_count(const CircularQueue *q)    { return q->count; }
int  cq_front_index(const CircularQueue *q) { return q->front; }
int  cq_rear_index(const CircularQueue *q)  { return q->rear; }

int cq_enqueue(CircularQueue *q, void *item) {
    if (cq_is_full(q)) return -1;
    q->buf[q->rear] = item;
    q->rear = (q->rear + 1) % q->cap;
    q->count++;
    return 0;
}
int cq_dequeue(CircularQueue *q, void **item) {
    if (cq_is_empty(q)) return -1;
    *item = q->buf[q->front];
    q->buf[q->front] = NULL;
    q->front = (q->front + 1) % q->cap;
    q->count--;
    return 0;
}
