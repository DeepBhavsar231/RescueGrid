/* SYNTHETIC graphs for unit tests ONLY. The real app uses OpenStreetMap data (data/nodes.csv, edges.csv). */
#ifndef TESTGRAPH_H
#define TESTGRAPH_H
#include <stdlib.h>
#include "graph.h"
#include "scenario.h"

static inline Graph *make_line(int n) {          /* 0-1-2-...-(n-1), each edge 1 minute, 500 m */
    Graph *g = graph_create(n);
    for (int i = 0; i < n; i++) graph_add_node(g, 100 + i, 12.97 + i * 0.001, 77.64);
    for (int i = 0; i + 1 < n; i++) graph_add_edge(g, i, i + 1, 500, 60);
    return g;
}
static inline Graph *make_grid(int rows, int cols) {   /* edge times 40..100 s, deterministic */
    Graph *g = graph_create(rows * cols);
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) graph_add_node(g, r * cols + c, 12.95 + r * 0.002, 77.60 + c * 0.002);
    for (int r = 0; r < rows; r++) for (int c = 0; c < cols; c++) {
        int u = r * cols + c;
        if (c + 1 < cols) graph_add_edge(g, u, u + 1, 300 + (u * 7) % 200, 40 + (u * 13) % 60);
        if (r + 1 < rows) graph_add_edge(g, u, u + cols, 300 + (u * 11) % 200, 40 + (u * 17) % 60);
    }
    return g;
}
/* hand-built scenario: fill incidents with set_inc, teams with set_team */
static inline Scenario *mk_scenario(int n_inc, int n_teams, double horizon) {
    Scenario *s = calloc(1, sizeof *s);
    s->n_incidents = n_inc; s->incidents = calloc((size_t)n_inc, sizeof(Emergency));
    s->n_teams = n_teams; s->teams = calloc((size_t)n_teams, sizeof(TeamSpec));
    s->horizon_min = horizon; s->seed = 0;
    return s;
}
static inline void set_inc(Scenario *s, int i, Category c, int node, Severity sev, int people, double T, double created, double service) {
    Emergency *e = &s->incidents[i];
    e->id = i + 1; e->cat = c; e->node = node; e->sev = sev; e->people = people; e->time_sens = T;
    e->priority = compute_priority(sev, people, T); e->created = created; e->service_min = service;
    e->assigned = e->arrived = e->completed = -1; e->status = ST_NOT_ARRIVED;
}
static inline void set_team(Scenario *s, int i, TeamType t, int node) { s->teams[i].type = t; s->teams[i].node = node; }
#endif
