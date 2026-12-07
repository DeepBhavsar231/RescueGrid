#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "linkedlist.h"

int main(void) {
    EventLog *l = log_create();
    assert(l->head == NULL && l->tail == NULL && log_count(l) == 0);
    for (int i = 0; i < 50; i++) {
        LogEntry e = { i * 1.5, 1, i, -1, "" };
        snprintf(e.msg, sizeof e.msg, "event %d", i);
        assert(log_append(l, &e) == 0);
        assert(l->tail->e.incident_id == i && l->head->e.incident_id == 0);   /* head fixed, tail moves */
    }
    assert(log_count(l) == 50 && l->tail->next == NULL);
    int i = 0;
    for (LogNode *n = l->head; n; n = n->next, i++) assert(n->e.incident_id == i);   /* chronological */
    assert(i == 50 && strcmp(l->tail->e.msg, "event 49") == 0);
    log_destroy(l);
    puts("test_linkedlist OK");
    return 0;
}
