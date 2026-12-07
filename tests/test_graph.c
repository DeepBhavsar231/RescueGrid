#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include "graph.h"

static void test_build(void) {
    Graph *g = graph_create(2);                    /* tiny cap forces realloc growth */
    for (int i = 0; i < 100; i++) assert(graph_add_node(g, 1000 + i, 12.9, 77.6) == i);
    assert(graph_add_edge(g, 0, 1, 100, 10) == 0);
    assert(g->m == 2 && g->nodes[0].degree == 1 && g->nodes[1].degree == 1);
    assert(g->nodes[0].head->to == 1 && g->nodes[1].head->to == 0);
    assert(graph_add_edge(g, 0, 500, 1, 1) == -1);       /* bad index */
    assert(graph_add_edge(g, 0, 2, -5, 1) == -1);        /* negative weight rejected */
    graph_free(g);
}

static void test_bfs(void) {
    /* component A: 0-1-2 ; component B: 3-4 ; isolated: 5 ; component C: 6-7-8-9 (largest) */
    Graph *g = graph_create(4);
    for (int i = 0; i < 10; i++) graph_add_node(g, i * 10, 12.9 + i * 0.001, 77.6);
    graph_add_edge(g, 0, 1, 1, 1); graph_add_edge(g, 1, 2, 1, 1);
    graph_add_edge(g, 3, 4, 1, 1);
    graph_add_edge(g, 6, 7, 1, 1); graph_add_edge(g, 7, 8, 1, 1); graph_add_edge(g, 8, 9, 1, 1);
    int comp[10], *sizes;
    assert(bfs_label_components(g, comp, &sizes) == 4);
    assert(sizes[0] == 3 && sizes[1] == 2 && sizes[2] == 1 && sizes[3] == 4);
    assert(comp[0] == comp[2] && comp[0] != comp[3] && comp[6] == comp[9]);
    free(sizes);
    int map[10];
    Graph *big = graph_largest_component(g, map);
    assert(big->n == 4 && big->m == 6);
    assert(map[0] == -1 && map[5] == -1 && map[6] == 0 && map[9] == 3);
    assert(big->nodes[0].osm_id == 60);
    int c2[4], *s2; assert(bfs_label_components(big, c2, &s2) == 1); free(s2);   /* now fully connected */
    graph_free(big); graph_free(g);
}

static void test_csv(void) {
    FILE *f = fopen("build/rg_nodes.csv", "w");
    fprintf(f, "node_id,lat,lon\n101,12.97,77.64\n202,12.98,77.65\n303,12.99,77.66\n404,13.00,77.70\n");
    fclose(f);
    f = fopen("build/rg_edges.csv", "w");
    fprintf(f, "src,dst,dist_m,time_s\n101,202,500,60\n202,303,300,40\n303,999,1,1\n");  /* 999 unknown */
    fclose(f);
    char err[128];
    Graph *g = graph_load_csv("build/rg_nodes.csv", "build/rg_edges.csv", err, sizeof err);
    assert(g && g->n == 4 && g->m == 4);                 /* unknown endpoint skipped */
    assert(g->nodes[0].osm_id == 101 && g->nodes[3].degree == 0);
    graph_free(g);
    assert(graph_load_csv("build/does_not_exist.csv", "build/rg_edges.csv", err, sizeof err) == NULL);
    assert(err[0] != 0);
}

int main(void) { test_build(); test_bfs(); test_csv(); puts("test_graph OK"); return 0; }
