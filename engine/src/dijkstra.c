/* dijkstra.c - Dijkstra with a handwritten min-heap and "lazy deletion".
 * Idea: repeatedly take the closest not-yet-finalised node, then relax its outgoing edges.
 * Because every weight >= 0, a node's distance is final the moment it is popped. */
#include "dijkstra.h"
#include "minheap.h"
#include "stack.h"
#include <math.h>
#include <stdlib.h>
#include <string.h>

int dijkstra_run(const Graph *g, int source, TargetFn is_target, void *ctx,
                 DijkstraResult *out, double *dist_out) {
    memset(out, 0, sizeof *out);
    out->target = -1;
    if (source < 0 || source >= g->n) return -1;

    int n = g->n;
    double *dist = malloc((size_t)n * sizeof(double));
    double *dm   = malloc((size_t)n * sizeof(double));     /* metres along the same best path */
    int *parent  = malloc((size_t)n * sizeof(int));
    char *done   = calloc((size_t)n, 1);
    MinHeap *h   = minheap_create(64);
    out->order   = malloc((size_t)n * sizeof(int));
    if (!out->order) { free(dist); free(dm); free(parent); free(done); minheap_destroy(h); return -1; }
    if (!dist || !dm || !parent || !done || !h) {
        free(out->order); out->order = NULL; free(dist); free(dm); free(parent); free(done); minheap_destroy(h); return -1;
    }
    for (int i = 0; i < n; i++) { dist[i] = INFINITY; dm[i] = INFINITY; parent[i] = -1; }
    dist[source] = 0; dm[source] = 0;
    long long seq = 0;
    minheap_insert(h, 0.0, seq++, source);

    int goal = -1;
    HeapItem it;
    while (minheap_extract(h, &it) == 0) {
        int u = it.value;
        if (done[u]) continue;                 /* stale heap entry */
        done[u] = 1; out->order[out->visited++] = u;
        if (is_target && is_target(u, ctx)) { goal = u; break; }   /* nearest eligible team finalised */
        for (Edge *e = g->nodes[u].head; e; e = e->next) {
            double nd = dist[u] + e->time_s;
            if (!done[e->to] && nd < dist[e->to]) {
                dist[e->to] = nd; dm[e->to] = dm[u] + e->dist_m; parent[e->to] = u;
                minheap_insert(h, nd, seq++, e->to);
            }
        }
    }

    if (goal >= 0) {
        /* Parent chain runs goal -> source. Push it on a stack, then pop: source -> goal. */
        Stack *st = stack_create(64);
        int len = 0;
        for (int v = goal; v != -1; v = parent[v]) { stack_push(st, v); len++; }
        out->path = malloc((size_t)len * sizeof(int));
        if (out->path) {
            int v, k = 0;
            while (stack_pop(st, &v) == 0) out->path[k++] = v;
            out->path_len = len;
            out->found = 1; out->target = goal;
            out->time_s = dist[goal]; out->dist_m = dm[goal];
        }
        stack_destroy(st);
    }
    if (dist_out) memcpy(dist_out, dist, (size_t)n * sizeof(double));
    free(dist); free(dm); free(parent); free(done); minheap_destroy(h);
    return 0;
}

void dijkstra_result_free(DijkstraResult *r) { free(r->path); free(r->order); r->path = NULL; r->order = NULL; r->path_len = 0; }

void path_reverse(int *path, int len) {
    for (int i = 0, j = len - 1; i < j; i++, j--) { int t = path[i]; path[i] = path[j]; path[j] = t; }
}
