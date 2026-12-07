/* allocator.c - "find a free team" and "mark it Assigned" happen in a single event-loop operation,
 * so two incidents can never be given the same team. */
#include "allocator.h"
#include "dijkstra.h"
#include <stdlib.h>
#include <string.h>

Allocator *allocator_create(const Graph *g) {
    Allocator *a = calloc(1, sizeof *a);
    if (!a) return NULL;
    a->g = g;
    a->goal_team = malloc((size_t)g->n * sizeof(int));
    if (!a->goal_team) { free(a); return NULL; }
    for (int i = 0; i < g->n; i++) a->goal_team[i] = -1;
    return a;
}
void allocator_destroy(Allocator *a) { if (a) { free(a->goal_team); free(a); } }

static int is_goal(int node, void *ctx) { return ((Allocator *)ctx)->goal_team[node] >= 0; }

int allocator_assign(Allocator *a, TeamTable *tt, const Emergency *e, Allocation *out) {
    memset(out, 0, sizeof *out);
    TeamType need = team_type_for_category(e->cat);

    for (int i = 0; i < tt->n; i++) {                       /* ascending id: lowest id wins if teams share a node */
        RescueTeam *t = &tt->t[i];
        if (t->status == TS_AVAILABLE && t->type == need) {
            out->candidates++;
            if (a->goal_team[t->node] < 0) a->goal_team[t->node] = i;
        }
    }
    if (out->candidates > 0) {
        DijkstraResult r;
        if (dijkstra_run(a->g, e->node, is_goal, a, &r, NULL) == 0 && r.found) {
            RescueTeam *t = &tt->t[a->goal_team[r.target]];
            t->status = TS_ASSIGNED; t->incident_id = e->id;          /* reservation */
            path_reverse(r.path, r.path_len);                         /* vehicle drives team -> incident */
            out->found = 1; out->team = t;
            out->time_s = r.time_s; out->dist_m = r.dist_m;
            out->route = r.path; out->route_len = r.path_len; r.path = NULL;
            out->visited = r.visited;
            out->visit_order = r.order; out->visit_len = r.visited; r.order = NULL;   /* hand over for the visualiser */
        }
        dijkstra_result_free(&r);
        for (int i = 0; i < tt->n; i++) a->goal_team[tt->t[i].node] = -1;   /* clear scratch */
    }
    return out->found;
}
void allocation_free(Allocation *al) { free(al->route); free(al->visit_order); al->route = NULL; al->visit_order = NULL; }
