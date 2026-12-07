/* linkedlist.h - Append-only event history (DSA #8). head + tail pointers => O(1) append. */
#ifndef LINKEDLIST_H
#define LINKEDLIST_H

typedef struct {
    double time_min;     /* virtual minutes since simulation start */
    int    kind;         /* free for caller: arrival, dispatch, ... */
    int    incident_id;
    int    team_id;
    char   msg[128];
} LogEntry;

typedef struct LogNode { LogEntry e; struct LogNode *next; } LogNode;
typedef struct { LogNode *head, *tail; int count; } EventLog;

EventLog *log_create(void);
void      log_destroy(EventLog *l);
int       log_append(EventLog *l, const LogEntry *e);   /* copies entry; 0 ok */
int       log_count(const EventLog *l);

#endif
