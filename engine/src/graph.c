/* graph.c - adjacency-list road graph + CSV loader. */
#include "graph.h"
#include "hashmap.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>

Graph *graph_create(int initial_cap) {
    Graph *g = calloc(1, sizeof *g);
    if (!g) return NULL;
    if (initial_cap < 16) initial_cap = 16;
    g->nodes = calloc((size_t)initial_cap, sizeof(Node));
    if (!g->nodes) { free(g); return NULL; }
    g->cap = initial_cap;
    return g;
}

void graph_free(Graph *g) {
    if (!g) return;
    for (int i = 0; i < g->n; i++) {
        Edge *e = g->nodes[i].head;
        while (e) { Edge *nx = e->next; free(e); e = nx; }
    }
    free(g->nodes);
    free(g);
}

int graph_add_node(Graph *g, long long osm_id, double lat, double lon) {
    if (g->n == g->cap) {
        int nc = g->cap * 2;
        Node *nn = realloc(g->nodes, (size_t)nc * sizeof(Node));
        if (!nn) return -1;
        memset(nn + g->cap, 0, (size_t)(nc - g->cap) * sizeof(Node));
        g->nodes = nn; g->cap = nc;
    }
    Node *nd = &g->nodes[g->n];
    nd->osm_id = osm_id; nd->lat = lat; nd->lon = lon; nd->head = NULL; nd->degree = 0;
    return g->n++;
}

int graph_add_edge_directed(Graph *g, int u, int v, double dist_m, double time_s) {
    if (u < 0 || v < 0 || u >= g->n || v >= g->n) return -1;
    if (dist_m < 0 || time_s < 0) return -1;          /* Dijkstra needs non-negative weights */
    Edge *e = malloc(sizeof *e);
    if (!e) return -1;
    e->to = v; e->dist_m = dist_m; e->time_s = time_s;
    e->next = g->nodes[u].head;                       /* O(1) insert at list head */
    g->nodes[u].head = e;
    g->nodes[u].degree++;
    g->m++;
    return 0;
}

int graph_add_edge(Graph *g, int u, int v, double dist_m, double time_s) {
    if (graph_add_edge_directed(g, u, v, dist_m, time_s) != 0) return -1;
    return graph_add_edge_directed(g, v, u, dist_m, time_s);
}

static int is_header(const char *line) {
    for (; *line; line++) {
        if ((*line >= '0' && *line <= '9') || *line == '-' || *line == '.') return 0;
        if ((*line >= 'a' && *line <= 'z') || (*line >= 'A' && *line <= 'Z')) return 1;
    }
    return 1;
}

Graph *graph_load_csv(const char *nodes_path, const char *edges_path, char *err, int errlen) {
    FILE *fn = fopen(nodes_path, "r");
    if (!fn) { snprintf(err, (size_t)errlen, "cannot open %s", nodes_path); return NULL; }
    FILE *fe = fopen(edges_path, "r");
    if (!fe) { fclose(fn); snprintf(err, (size_t)errlen, "cannot open %s", edges_path); return NULL; }

    Graph *g = graph_create(1024);
    HashMap *idmap = hashmap_create(1024);          /* osm id -> index+1 (0 means absent) */
    char line[512];
    if (!g || !idmap) { snprintf(err, (size_t)errlen, "out of memory"); goto fail; }

    while (fgets(line, sizeof line, fn)) {
        long long id; double lat, lon;
        if (is_header(line)) continue;
        if (sscanf(line, "%lld,%lf,%lf", &id, &lat, &lon) != 3) continue;
        int idx = graph_add_node(g, id, lat, lon);
        if (idx < 0) { snprintf(err, (size_t)errlen, "out of memory"); goto fail; }
        hashmap_put(idmap, id, (void *)(intptr_t)(idx + 1));
    }
    while (fgets(line, sizeof line, fe)) {
        long long a, b; double d, t;
        if (is_header(line)) continue;
        if (sscanf(line, "%lld,%lld,%lf,%lf", &a, &b, &d, &t) != 4) continue;
        void *pa, *pb;
        if (!hashmap_get(idmap, a, &pa) || !hashmap_get(idmap, b, &pb)) continue; /* unknown endpoint */
        if (a == b) continue;
        graph_add_edge(g, (int)(intptr_t)pa - 1, (int)(intptr_t)pb - 1, d, t);
    }
    if (g->n == 0) { snprintf(err, (size_t)errlen, "%s contains no nodes", nodes_path); goto fail; }
    fclose(fn); fclose(fe); hashmap_destroy(idmap);
    return g;
fail:
    fclose(fn); fclose(fe); hashmap_destroy(idmap); graph_free(g);
    return NULL;
}
