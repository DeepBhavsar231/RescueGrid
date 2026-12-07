/* linkedlist.c - singly linked list with tail pointer: append is O(1), no traversal needed. */
#include "linkedlist.h"
#include <stdlib.h>

EventLog *log_create(void) { return calloc(1, sizeof(EventLog)); }
int log_count(const EventLog *l) { return l->count; }

int log_append(EventLog *l, const LogEntry *e) {
    LogNode *n = malloc(sizeof *n);
    if (!n) return -1;
    n->e = *e; n->next = NULL;
    if (l->tail) l->tail->next = n; else l->head = n;   /* empty list: head and tail both become n */
    l->tail = n;
    l->count++;
    return 0;
}

void log_destroy(EventLog *l) {
    if (!l) return;
    LogNode *n = l->head;
    while (n) { LogNode *nx = n->next; free(n); n = nx; }
    free(l);
}
