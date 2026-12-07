/* scenario.c - builds the whole experiment from a seed BEFORE any strategy runs.
 * Incidents/teams sit on random NODES of the graph (never random coordinates). */
#include "scenario.h"
#include "rng.h"
#include <math.h>
#include <stdlib.h>

ScenarioConfig scenario_config_default(void) {
    ScenarioConfig c = { 40, 120.0, 4, 3, 2, 1 };
    return c;
}

static int pick_weighted(Rng *r, const int *w, int n) {
    int total = 0, x;
    for (int i = 0; i < n; i++) total += w[i];
    x = rng_range(r, 0, total - 1);
    for (int i = 0; i < n; i++) { if (x < w[i]) return i; x -= w[i]; }
    return n - 1;
}

Scenario *scenario_generate(const Graph *g, unsigned long long seed, const ScenarioConfig *cfg) {
    if (!g || g->n < 1 || !cfg || cfg->target_incidents < 1 || cfg->horizon_min <= 0) return NULL;
    int nt = cfg->n_amb + cfg->n_fire + cfg->n_police + cfg->n_disaster;
    if (nt < 1 || nt > MAX_TEAMS) return NULL;
    Scenario *s = calloc(1, sizeof *s);
    if (!s) return NULL;
    Rng r; rng_seed(&r, seed);
    s->seed = seed; s->horizon_min = cfg->horizon_min;

    s->n_teams = nt;
    s->teams = calloc((size_t)nt, sizeof(TeamSpec));
    int counts[NUM_TEAM_TYPES] = { cfg->n_amb, cfg->n_fire, cfg->n_police, cfg->n_disaster }, k = 0;
    for (int ty = 0; ty < NUM_TEAM_TYPES; ty++)
        for (int i = 0; i < counts[ty]; i++) { s->teams[k].type = (TeamType)ty; s->teams[k].node = rng_range(&r, 0, g->n - 1); k++; }

    int cap = cfg->target_incidents * 3 + 16;
    s->incidents = calloc((size_t)cap, sizeof(Emergency));
    if (!s->teams || !s->incidents) { scenario_free(s); return NULL; }
    const int cat_w[NUM_CATEGORIES] = {30, 25, 20, 15, 10};
    const int sev_w[NUM_SEVERITIES] = {25, 35, 25, 15};      /* Low, Medium, High, Critical */
    double mean_gap = cfg->horizon_min / cfg->target_incidents, t = 0;
    while (s->n_incidents < cap) {
        t += -mean_gap * log(1.0 - rng_double(&r));           /* exponential gaps = Poisson arrivals */
        if (t >= cfg->horizon_min) break;
        Emergency *e = &s->incidents[s->n_incidents];
        e->id = ++s->n_incidents;
        e->cat = (Category)pick_weighted(&r, cat_w, NUM_CATEGORIES);
        e->node = rng_range(&r, 0, g->n - 1);
        e->lat = g->nodes[e->node].lat; e->lon = g->nodes[e->node].lon;
        e->sev = (Severity)pick_weighted(&r, sev_w, NUM_SEVERITIES);
        e->people = rng_range(&r, 1, 60);
        e->time_sens = rng_range(&r, 0, 100);
        e->priority = compute_priority(e->sev, e->people, e->time_sens);
        e->created = t; e->assigned = e->arrived = e->completed = -1;
        e->team_id = 0; e->status = ST_NOT_ARRIVED;
        e->service_min = 5.0 + 15.0 * rng_double(&r);
    }
    return s;
}
void scenario_free(Scenario *s) { if (s) { free(s->teams); free(s->incidents); free(s); } }
