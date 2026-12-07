/* allocator.h - choose the nearest free compatible team with Dijkstra and reserve it atomically. */
#ifndef ALLOCATOR_H
#define ALLOCATOR_H
#include "graph.h"
#include "emergency.h"

typedef struct { const Graph *g; int *goal_team; } Allocator;   /* goal_team[node] = team index or -1 (scratch) */
typedef struct {
    int found;
    RescueTeam *team;
    double time_s, dist_m;
    int *route; int route_len;     /* node indices, TEAM -> INCIDENT */
    int visited;                   /* nodes Dijkstra finalised */
    int candidates;                /* free compatible teams considered */
    int *visit_order; int visit_len;   /* Dijkstra exploration order (node indices) */
} Allocation;

Allocator *allocator_create(const Graph *g);
void allocator_destroy(Allocator *a);
/* Finds nearest free compatible team and marks it Assigned in one sequential operation. */
int  allocator_assign(Allocator *a, TeamTable *tt, const Emergency *e, Allocation *out);
void allocation_free(Allocation *al);
#endif
