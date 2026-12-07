#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include "dijkstra.h"

/* Diamond with a shortcut trap:
 *  0 --10-- 1 --10-- 3         0->3 via 1 costs 20
 *  0 --5--- 2 --20-- 3         0->3 via 2 costs 25
 *  0 ------ 3 direct costs 30
 *  4 is isolated. 5 --1-- 6 is another island. */
static Graph *build(void) {
    Graph *g = graph_create(8);
    for (int i = 0; i < 7; i++) graph_add_node(g, i, 12.9 + i * 0.001, 77.6);
    graph_add_edge(g, 0, 1, 100, 10); graph_add_edge(g, 1, 3, 100, 10);
    graph_add_edge(g, 0, 2, 50, 5);   graph_add_edge(g, 2, 3, 200, 20);
    graph_add_edge(g, 0, 3, 300, 30);
    graph_add_edge(g, 5, 6, 10, 1);
    return g;
}
static int is3(int node, void *ctx) { (void)ctx; return node == 3; }
static int in_set(int node, void *ctx) { return ((int *)ctx)[node]; }

int main(void) {
    Graph *g = build();
    DijkstraResult r;

    assert(dijkstra_run(g, 0, is3, NULL, &r, NULL) == 0);
    assert(r.found && r.target == 3 && fabs(r.time_s - 20) < 1e-9 && fabs(r.dist_m - 200) < 1e-9);
    assert(r.path_len == 3 && r.path[0] == 0 && r.path[1] == 1 && r.path[2] == 3);   /* source -> target */
    path_reverse(r.path, r.path_len);
    assert(r.path[0] == 3 && r.path[2] == 0);                                          /* team -> incident */
    dijkstra_result_free(&r);

    /* full run: all distances */
    double d[7];
    assert(dijkstra_run(g, 0, NULL, NULL, &r, d) == 0);
    assert(!r.found && r.visited == 4);                  /* only the 4 reachable nodes finalised */
    assert(d[0] == 0 && d[1] == 10 && d[2] == 5 && d[3] == 20);
    assert(isinf(d[4]) && isinf(d[5]));
    dijkstra_result_free(&r);

    /* unreachable target */
    int set[7] = {0}; set[5] = 1;
    assert(dijkstra_run(g, 0, in_set, set, &r, NULL) == 0);
    assert(!r.found && r.path == NULL);
    dijkstra_result_free(&r);

    /* nearest of several candidates: nodes 1 (10s), 2 (5s), 3 (20s) -> must pick 2 and stop early */
    int cand[7] = {0}; cand[1] = cand[2] = cand[3] = 1;
    assert(dijkstra_run(g, 0, in_set, cand, &r, NULL) == 0);
    assert(r.found && r.target == 2 && r.time_s == 5 && r.visited == 2);   /* early exit: 0 and 2 only */
    dijkstra_result_free(&r);

    /* source is itself a target: zero-length route */
    int self[7] = {0}; self[0] = 1;
    assert(dijkstra_run(g, 0, in_set, self, &r, NULL) == 0);
    assert(r.found && r.path_len == 1 && r.time_s == 0);
    dijkstra_result_free(&r);

    assert(dijkstra_run(g, 99, NULL, NULL, &r, NULL) == -1);   /* bad source */

    /* cross-check against Bellman-Ford style brute force on a random graph */
    srand(7);
    Graph *rg = graph_create(4);
    int N = 60;
    for (int i = 0; i < N; i++) graph_add_node(rg, i, 0, 0);
    for (int i = 0; i < 150; i++) {
        int a = rand() % N, b = rand() % N;
        if (a != b) graph_add_edge(rg, a, b, 1, 1 + rand() % 20);
    }
    double best[60];
    for (int i = 0; i < N; i++) best[i] = INFINITY;
    best[0] = 0;
    for (int pass = 0; pass < N; pass++)
        for (int u = 0; u < N; u++)
            for (Edge *e = rg->nodes[u].head; e; e = e->next)
                if (best[u] + e->time_s < best[e->to]) best[e->to] = best[u] + e->time_s;
    double dd[60];
    assert(dijkstra_run(rg, 0, NULL, NULL, &r, dd) == 0);
    for (int i = 0; i < N; i++) assert(dd[i] == best[i] || (isinf(dd[i]) && isinf(best[i])));
    dijkstra_result_free(&r);
    graph_free(rg); graph_free(g);
    puts("test_dijkstra OK");
    return 0;
}
