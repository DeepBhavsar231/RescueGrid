/* bfs.c - Breadth-First Search (DSA #10): label connected components, keep the largest.
 * Roads are two-way in this build, so plain BFS is enough (SCC would be needed for one-way streets). */
#include "graph.h"
#include <stdlib.h>

/* comp[v] = component id of v. Returns number of components; *sizes_out gets malloc'd size array. */
int bfs_label_components(const Graph *g, int *comp, int **sizes_out) {
    int *queue = malloc((size_t)(g->n ? g->n : 1) * sizeof(int));   /* plain array queue, head/tail */
    int *sizes = malloc((size_t)(g->n ? g->n : 1) * sizeof(int));
    if (!queue || !sizes) { free(queue); free(sizes); return -1; }
    for (int i = 0; i < g->n; i++) comp[i] = -1;
    int nc = 0;
    for (int s = 0; s < g->n; s++) {
        if (comp[s] != -1) continue;
        int head = 0, tail = 0, size = 0;
        queue[tail++] = s; comp[s] = nc;
        while (head < tail) {
            int u = queue[head++]; size++;
            for (Edge *e = g->nodes[u].head; e; e = e->next)
                if (comp[e->to] == -1) { comp[e->to] = nc; queue[tail++] = e->to; }
        }
        sizes[nc++] = size;
    }
    free(queue);
    if (sizes_out) *sizes_out = sizes; else free(sizes);
    return nc;
}

/* Build a new graph holding only the largest component. old_to_new (optional, size g->n): -1 if dropped. */
Graph *graph_largest_component(const Graph *g, int *old_to_new) {
    int *comp = malloc((size_t)(g->n ? g->n : 1) * sizeof(int));
    int *map  = malloc((size_t)(g->n ? g->n : 1) * sizeof(int));
    int *sizes = NULL;
    if (!comp || !map) { free(comp); free(map); return NULL; }
    int nc = bfs_label_components(g, comp, &sizes);
    if (nc < 0) { free(comp); free(map); return NULL; }
    int best = 0;
    for (int c = 1; c < nc; c++) if (sizes[c] > sizes[best]) best = c;   /* lowest id wins ties */

    Graph *out = graph_create(nc > 0 ? sizes[best] : 16);
    if (out) {
        for (int i = 0; i < g->n; i++) {
            map[i] = -1;
            if (comp[i] == best) map[i] = graph_add_node(out, g->nodes[i].osm_id, g->nodes[i].lat, g->nodes[i].lon);
        }
        for (int i = 0; i < g->n; i++) {
            if (map[i] < 0) continue;
            /* adjacency list is prepended, so copying reverses order; harmless for correctness */
            for (Edge *e = g->nodes[i].head; e; e = e->next)
                graph_add_edge_directed(out, map[i], map[e->to], e->dist_m, e->time_s);
        }
    }
    if (old_to_new) for (int i = 0; i < g->n; i++) old_to_new[i] = map[i];
    free(comp); free(map); free(sizes);
    return out;
}
