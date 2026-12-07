/* simulation.c - discrete-event simulation. The clock jumps from event to event (min-heap).
 * FCFS vs PRIORITY differ ONLY in the key given to the pending max-heap:
 *   PRIORITY -> key = priority score;  FCFS -> key = 0 for everyone, so the heap's tie-break
 *   (earlier creation time, then smaller id) gives strict arrival order. */
#include "simulation.h"
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

const char *strategy_name(Strategy s) { return s == STRAT_FCFS ? "FCFS" : "PRIORITY"; }

static void note(Simulation *s, int kind, int inc_id, int team_id, const char *fmt, ...) {
    LogEntry e; memset(&e, 0, sizeof e);
    e.time_min = s->clock; e.kind = kind; e.incident_id = inc_id; e.team_id = team_id;
    va_list ap; va_start(ap, fmt); vsnprintf(e.msg, sizeof e.msg, fmt, ap); va_end(ap);
    log_append(s->log, &e);
}

static int schedule(Simulation *s, double t, EventType type, int inc_id) {
    if (s->ev_n == s->ev_cap) {
        SimEvent *n = realloc(s->ev, (size_t)s->ev_cap * 2 * sizeof(SimEvent));
        if (!n) return -1;
        s->ev = n; s->ev_cap *= 2;
    }
    s->ev[s->ev_n] = (SimEvent){ t, type, inc_id };
    /* tie-break at equal time: event type first, then incident id => deterministic order */
    return minheap_insert(s->events, t, (long long)type * 1000000LL + inc_id, s->ev_n++);
}

static void record_sample(Simulation *s) {
    if (s->n_samples == s->cap_samples) {
        Sample *n = realloc(s->samples, (size_t)s->cap_samples * 2 * sizeof(Sample));
        if (!n) return;
        s->samples = n; s->cap_samples *= 2;
    }
    int pend = maxheap_size(s->pending);
    s->samples[s->n_samples++] = (Sample){ s->clock, s->arrived, s->completed, pend, s->arrived - s->completed - pend };
}

static Simulation *sim_create_ex(const Graph *g, const Scenario *sc, Strategy strat, int external) {
    Simulation *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    s->external_arrivals = external; s->last_assign_idx = -1;
    s->g = g; s->sc = sc; s->strat = strat; s->n_inc = sc->n_incidents;
    s->inc = calloc((size_t)(s->n_inc ? s->n_inc : 1), sizeof(Emergency));
    s->routes = calloc((size_t)(s->n_inc ? s->n_inc : 1), sizeof(Route));
    s->teams = teams_create(sc->teams, sc->n_teams);
    s->alloc = allocator_create(g);
    s->inc_map = hashmap_create(64); s->team_map = hashmap_create(16);
    s->ev_cap = 64; s->ev = malloc((size_t)s->ev_cap * sizeof(SimEvent));
    s->events = minheap_create(64); s->pending = maxheap_create(32); s->log = log_create(); s->incoming = cq_create(8);
    s->cap_samples = 64; s->samples = malloc((size_t)s->cap_samples * sizeof(Sample));
    if (!s->inc || !s->routes || !s->teams || !s->alloc || !s->inc_map || !s->team_map ||
        !s->ev || !s->events || !s->pending || !s->log || !s->incoming || !s->samples) { sim_destroy(s); return NULL; }
    memcpy(s->inc, sc->incidents, (size_t)s->n_inc * sizeof(Emergency));   /* scenario itself stays untouched */
    for (int i = 0; i < s->n_inc; i++) {
        s->inc[i].assigned = s->inc[i].arrived = s->inc[i].completed = -1;
        s->inc[i].team_id = 0; s->inc[i].status = ST_NOT_ARRIVED;
        hashmap_put(s->inc_map, s->inc[i].id, &s->inc[i]);
    }
    for (int i = 0; i < s->teams->n; i++) hashmap_put(s->team_map, s->teams->t[i].id, &s->teams->t[i]);
    if (s->n_inc > 0 && !external) schedule(s, s->inc[0].created, EV_INCIDENT_ARRIVAL, s->inc[0].id);
    s->next_arrival = 1;
    record_sample(s);
    return s;
}

Simulation *sim_create(const Graph *g, const Scenario *sc, Strategy strat) { return sim_create_ex(g, sc, strat, 0); }
Simulation *sim_create_live(const Graph *g, const Scenario *sc, Strategy strat) { return sim_create_ex(g, sc, strat, 1); }

void sim_destroy(Simulation *s) {
    if (!s) return;
    if (s->routes) for (int i = 0; i < s->n_inc; i++) { free(s->routes[i].nodes); free(s->routes[i].visit_order); }
    free(s->inc); free(s->routes); free(s->ev); free(s->samples);
    teams_destroy(s->teams); allocator_destroy(s->alloc);
    hashmap_destroy(s->inc_map); hashmap_destroy(s->team_map);
    minheap_destroy(s->events); maxheap_destroy(s->pending); log_destroy(s->log); cq_destroy(s->incoming);
    free(s);
}

static Emergency *find_inc(Simulation *s, int id) { void *p = NULL; hashmap_get(s->inc_map, id, &p); return p; }
static RescueTeam *find_team(Simulation *s, int id) { void *p = NULL; hashmap_get(s->team_map, id, &p); return p; }

/* id=0 adds a team; existing assignments cannot be edited. Stable storage keeps hash pointers valid. */
int sim_manage_team(Simulation *s, int id, int type, int node, int available) {
    if (!s || type < 0 || type >= NUM_TEAM_TYPES || node < 0 || node >= s->g->n || (available != 0 && available != 1)) return -1;
    RescueTeam *t;
    if (id == 0) {
        if (s->teams->n >= MAX_TEAMS) return -2;
        t = &s->teams->t[s->teams->n];
        memset(t, 0, sizeof *t);
        t->id = s->teams->n + 1;
        snprintf(t->label, sizeof t->label, "T%d", t->id);
        t->joined_min = s->clock;
        if (hashmap_put(s->team_map, t->id, t) != 0) return -2;
        s->teams->n++;
    } else {
        t = find_team(s, id);
        if (!t || t->incident_id || (t->status != TS_AVAILABLE && t->status != TS_OFF_DUTY)) return -3;
    }
    t->type = (TeamType)type; t->node = node;
    t->status = available ? TS_AVAILABLE : TS_OFF_DUTY;
    note(s, 5, 0, t->id, "%s %s: %s, node %d, %s", id ? "Updated" : "Added", t->label, team_type_name(t->type), node, team_status_name(t->status));
    sim_dispatch(s); record_sample(s);
    return t->id;
}

void sim_register_arrival(Simulation *s, Emergency *e) {
    e->status = ST_PENDING; s->arrived++;
    PQItem it = { s->strat == STRAT_PRIORITY ? e->priority : 0.0, e->created, e->id };
    maxheap_insert(s->pending, it);
    note(s, 1, e->id, 0, "%s incident #%d (%s, priority %.1f) reported", category_name(e->cat), e->id, severity_name(e->sev), e->priority);
    if (!s->external_arrivals && s->next_arrival < s->n_inc) {   /* compare mode: schedule the next arrival */
        Emergency *nx = &s->inc[s->next_arrival++];
        schedule(s, nx->created, EV_INCIDENT_ARRIVAL, nx->id);
    }
}

static void handle_event(Simulation *s, const SimEvent *ev) {
    Emergency *e = find_inc(s, ev->incident_id);
    if (!e) return;
    switch (ev->type) {
    case EV_INCIDENT_ARRIVAL: {
        void *item = NULL;
        if (cq_enqueue(s->incoming,e)==0) {
            if (s->incoming->count>s->max_occupancy) s->max_occupancy=s->incoming->count;
            if(cq_dequeue(s->incoming,&item)==0) sim_register_arrival(s,item);
        }
        break; }
    case EV_TEAM_ARRIVAL: {
        RescueTeam *t = find_team(s, e->team_id);
        e->arrived = ev->time; e->status = ST_AT_SCENE;
        team_mark_at_scene(s->teams, t);
        schedule(s, ev->time + e->service_min, EV_SERVICE_DONE, e->id);
        note(s, 3, e->id, t->id, "%s reached %s incident #%d", t->label, category_name(e->cat), e->id);
        break; }
    case EV_SERVICE_DONE: {
        RescueTeam *t = find_team(s, e->team_id);
        e->completed = ev->time; e->status = ST_COMPLETED; s->completed++;
        team_release(s->teams, t, e->node);                     /* free again, standing at the incident */
        note(s, 4, e->id, t->id, "%s finished incident #%d and is available", t->label, e->id);
        break; }
    }
}

/* Try pending incidents in strategy order. An incident that cannot be served is set aside and
 * re-inserted afterwards, so it never blocks others (no head-of-line blocking). */
void sim_dispatch(Simulation *s) {
    int n = maxheap_size(s->pending);
    if (n == 0) return;
    PQItem *deferred = malloc((size_t)n * sizeof(PQItem));
    if (!deferred) return;
    int nd = 0;
    PQItem it;
    while (maxheap_extract(s->pending, &it) == 0) {
        Emergency *e = find_inc(s, it.id);
        Allocation al;
        if (teams_available_of_type(s->teams, team_type_for_category(e->cat)) == 0 ||
            !allocator_assign(s->alloc, s->teams, e, &al)) { deferred[nd++] = it; continue; }
        RescueTeam *t = al.team;
        e->assigned = s->clock; e->status = ST_ASSIGNED; e->team_id = t->id;
        team_mark_on_the_way(s->teams, t);
        int idx = (int)(e - s->inc);
        Route *rt = &s->routes[idx];
        rt->nodes = al.route; rt->n = al.route_len; al.route = NULL;
        rt->dist_m = al.dist_m; rt->time_min = al.time_s / 60.0; rt->start_min = s->clock;
        rt->team_id = t->id; rt->candidates = al.candidates; rt->visited = al.visited;
        rt->visit_order = al.visit_order; rt->visit_len = al.visit_len; al.visit_order = NULL;
        s->assign_seq++; s->last_assign_idx = idx;
        schedule(s, s->clock + rt->time_min, EV_TEAM_ARRIVAL, e->id);
        note(s, 2, e->id, t->id, "%s incident #%d (%s, priority %.1f) assigned to %s, %.1f min away",
             category_name(e->cat), e->id, severity_name(e->sev), e->priority, t->label, rt->time_min);
    }
    for (int i = 0; i < nd; i++) maxheap_insert(s->pending, deferred[i]);
    free(deferred);
}

int sim_step(Simulation *s, double horizon_min, int drain) {
    HeapItem top;
    if (minheap_peek(s->events, &top) != 0) return 0;
    if (!drain && top.key > horizon_min) return 0;
    double t = top.key;
    if (t > s->clock) s->clock = t;          /* never move the clock backwards (live mode: dispatcher may be ahead) */
    while (minheap_peek(s->events, &top) == 0 && top.key == t) {   /* every event at this instant */
        minheap_extract(s->events, &top);
        SimEvent ev = s->ev[top.value];
        handle_event(s, &ev);
    }
    sim_dispatch(s);
    record_sample(s);
    return 1;
}

void sim_run(Simulation *s, double horizon_min, int drain) {
    while (sim_step(s, horizon_min, drain)) { }
    if (s->clock < horizon_min) s->clock = horizon_min;
}
