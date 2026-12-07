/* circular_queue.h - Bounded ring buffer (DSA #5).
 * Full vs empty is told apart by a separate count (not by front==rear).
 * Used sequentially in the event loop. */
#ifndef CIRCULAR_QUEUE_H
#define CIRCULAR_QUEUE_H

typedef struct { void **buf; int cap, front, rear, count; } CircularQueue;

CircularQueue *cq_create(int cap);
void cq_destroy(CircularQueue *q);
int  cq_enqueue(CircularQueue *q, void *item);   /* 0 ok, -1 full  */
int  cq_dequeue(CircularQueue *q, void **item);  /* 0 ok, -1 empty */
int  cq_is_full(const CircularQueue *q);
int  cq_is_empty(const CircularQueue *q);
int  cq_count(const CircularQueue *q);
int  cq_front_index(const CircularQueue *q);     /* index of next item to dequeue */
int  cq_rear_index(const CircularQueue *q);      /* index where next item goes    */

#endif
