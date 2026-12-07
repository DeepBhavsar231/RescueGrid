/* dijkstra.h - Dijkstra's shortest path with a min-heap (DSA #2).
 * Weight = travel time. Search starts at the incident and stops the moment it
 * finalises the first node that satisfies is_target (a free compatible team there). */
#ifndef DIJKSTRA_H
#define DIJKSTRA_H
#include "graph.h"

typedef int (*TargetFn)(int node, void *ctx);   /* return non-zero if node is an acceptable goal */

typedef struct {
    int     found;
    int     target;      /* node index of goal                         */
    double  time_s;      /* total travel time                          */
    double  dist_m;      /* total road distance                        */
    int    *path;        /* node indices, SOURCE -> TARGET (via stack) */
    int     path_len;
    int     visited;     /* nodes finalised (popped) by the search     */
    int    *order;       /* the finalised nodes in the order they were popped (for the visualiser) */
} DijkstraResult;

/* dist_out: optional array of size g->n filled with shortest times (INFINITY if unreached).
 * Pass is_target = NULL to explore the whole graph. Free with dijkstra_result_free. */
int  dijkstra_run(const Graph *g, int source, TargetFn is_target, void *ctx,
                  DijkstraResult *out, double *dist_out);
void dijkstra_result_free(DijkstraResult *r);
void path_reverse(int *path, int len);   /* flip route to TARGET -> SOURCE (team drives to incident) */

#endif
