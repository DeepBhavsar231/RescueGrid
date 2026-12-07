/* json.h - hand-written JSON text builder (no library). Every value comes from live engine state. */
#ifndef JSON_H
#define JSON_H
#include <stddef.h>
#include "threads.h"
#include "metrics.h"

typedef struct { char *s; size_t len, cap; int oom; } Buf;
void buf_init(Buf *b);
void buf_free(Buf *b);
void buf_printf(Buf *b, const char *fmt, ...);
void buf_num(Buf *b, double v);            /* NaN/inf -> null */
void buf_str(Buf *b, const char *s);       /* quoted + escaped */

void json_metrics(Buf *b, const Metrics *m);
char *json_snapshot(Live *l);              /* one JSON object, malloc'd, no trailing newline */
char *json_comparison(const Scenario *sc, const Metrics *fcfs, const Metrics *prio);
char *json_hello(const Graph *kept, int raw_nodes, int n_components, const int *sizes, int n_sizes);
#endif
