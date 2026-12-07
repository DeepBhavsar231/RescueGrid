/* graph.h - Road network as an adjacency list (DSA #1).
 * Each intersection is a Node; each Node owns a singly linked list of Edges.
 * Space is O(V+E) - far smaller than a V x V matrix for a sparse road map. */
#ifndef GRAPH_H
#define GRAPH_H

typedef struct Edge {
    int to;              /* index of destination node            */
    double dist_m;       /* road length in metres                */
    double time_s;       /* travel time in seconds (Dijkstra weight) */
    struct Edge *next;
} Edge;

typedef struct {
    long long osm_id;    /* id from nodes.csv                    */
    double lat, lon;
    Edge *head;          /* adjacency list                       */
    int degree;
} Node;

typedef struct {
    Node *nodes;
    int n, cap;          /* node count / allocated capacity      */
    long long m;         /* number of directed edges stored      */
} Graph;

Graph *graph_create(int initial_cap);
void   graph_free(Graph *g);
int    graph_add_node(Graph *g, long long osm_id, double lat, double lon); /* returns index or -1 */
int    graph_add_edge_directed(Graph *g, int u, int v, double dist_m, double time_s);
int    graph_add_edge(Graph *g, int u, int v, double dist_m, double time_s); /* two-way road */

/* Parse nodes.csv (id,lat,lon) and edges.csv (src,dst,dist_m,time_s). Header lines are skipped.
 * Returns NULL and writes a message to err on failure. */
Graph *graph_load_csv(const char *nodes_path, const char *edges_path, char *err, int errlen);

/* BFS (DSA #10) - see bfs.c */
int    bfs_label_components(const Graph *g, int *comp, int **sizes_out);
Graph *graph_largest_component(const Graph *g, int *old_to_new);

#endif
