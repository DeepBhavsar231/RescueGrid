#include <assert.h>
#include <math.h>
#include <stdio.h>
#include <string.h>
#include "testgraph.h"
#include "simulation.h"
#include "metrics.h"
#include "allocator.h"

#define NEAR(a, b) (fabs((a) - (b)) < 1e-9)

static void test_priority_and_compat(void) {
    assert(NEAR(compute_priority(SEV_CRITICAL, 50, 100), 100.0));
    assert(NEAR(compute_priority(SEV_LOW, 1, 0), 0.5 * 25 + 0.3 * 2));
    assert(NEAR(people_score(80), 100.0) && NEAR(people_score(25), 50.0) && NEAR(people_score(-3), 0.0));   /* cap at 50 */
    assert(NEAR(compute_priority(SEV_HIGH, 10, 40), 37.5 + 0.3 * 20 + 8));
    assert(severity_score(SEV_MEDIUM) == 50 && severity_score(SEV_HIGH) == 75);
    assert(team_type_for_category(CAT_MEDICAL) == TEAM_AMBULANCE && team_type_for_category(CAT_ACCIDENT) == TEAM_AMBULANCE);
    assert(team_type_for_category(CAT_FIRE) == TEAM_FIRE && team_type_for_category(CAT_POLICE) == TEAM_POLICE);
    assert(team_type_for_category(CAT_DISASTER) == TEAM_DISASTER);
}

static void test_scenario_determinism(void) {
    Graph *g = make_grid(15, 15);
    ScenarioConfig cfg = scenario_config_default();
    Scenario *a = scenario_generate(g, 123, &cfg), *b = scenario_generate(g, 123, &cfg), *c = scenario_generate(g, 124, &cfg);
    assert(a && a->n_incidents == b->n_incidents && a->n_incidents > 10);
    assert(memcmp(a->incidents, b->incidents, (size_t)a->n_incidents * sizeof(Emergency)) == 0);
    assert(memcmp(a->teams, b->teams, (size_t)a->n_teams * sizeof(TeamSpec)) == 0);
    assert(a->n_incidents != c->n_incidents || memcmp(a->incidents, c->incidents, sizeof(Emergency)) != 0);   /* different seed differs */
    int cnt[NUM_TEAM_TYPES] = {0};
    for (int i = 0; i < a->n_teams; i++) { cnt[a->teams[i].type]++; assert(a->teams[i].node >= 0 && a->teams[i].node < g->n); }
    assert(a->n_teams == 10 && cnt[0] == 4 && cnt[1] == 3 && cnt[2] == 2 && cnt[3] == 1);
    double prev = 0;
    for (int i = 0; i < a->n_incidents; i++) {
        const Emergency *e = &a->incidents[i];
        assert(e->id == i + 1 && e->node >= 0 && e->node < g->n);
        assert(e->lat == g->nodes[e->node].lat && e->lon == g->nodes[e->node].lon);     /* coordinates come from the graph */
        assert(e->created >= prev && e->created < 120.0); prev = e->created;
        assert(e->service_min >= 5.0 && e->service_min <= 20.0);
        assert(e->people >= 1 && e->people <= 60 && e->time_sens >= 0 && e->time_sens <= 100);
        assert(NEAR(e->priority, compute_priority(e->sev, e->people, e->time_sens)));
    }
    scenario_free(a); scenario_free(b); scenario_free(c); graph_free(g);
    printf("  scenario: deterministic, valid nodes, 4/3/2/1 teams\n");
}

static void test_allocator(void) {
    Graph *g = make_line(12);
    TeamSpec sp[3] = { {2, TEAM_AMBULANCE}, {11, TEAM_AMBULANCE}, {0, TEAM_POLICE} };
    TeamTable *tt = teams_create(sp, 3);
    Allocator *al = allocator_create(g);
    Emergency e = {0}; e.id = 1; e.cat = CAT_MEDICAL; e.node = 4;
    Allocation a;
    assert(allocator_assign(al, tt, &e, &a) == 1 && a.team->id == 1 && a.candidates == 2);   /* nearest = team at node 2 */
    assert(a.route_len == 3 && a.route[0] == 2 && a.route[2] == 4 && NEAR(a.time_s, 120) && NEAR(a.dist_m, 1000));
    assert(tt->t[0].status == TS_ASSIGNED && tt->t[0].incident_id == 1);
    allocation_free(&a);
    e.id = 2;
    assert(allocator_assign(al, tt, &e, &a) == 1 && a.team->id == 2 && a.candidates == 1);   /* first team is reserved */
    assert(NEAR(a.time_s, 7 * 60));
    allocation_free(&a);
    e.id = 3;
    assert(allocator_assign(al, tt, &e, &a) == 0 && a.candidates == 0 && a.route == NULL);   /* all ambulances busy: no double assignment */
    e.id = 4; e.cat = CAT_FIRE;
    assert(allocator_assign(al, tt, &e, &a) == 0);                                            /* no compatible team exists */
    e.id = 5; e.cat = CAT_POLICE;
    assert(allocator_assign(al, tt, &e, &a) == 1 && a.team->type == TEAM_POLICE);            /* type matching */
    allocation_free(&a);
    team_release(tt, &tt->t[0], 4);                                                           /* released team stands at incident node */
    assert(tt->t[0].status == TS_AVAILABLE && tt->t[0].node == 4 && teams_available_of_type(tt, TEAM_AMBULANCE) == 1);
    for (int i = 0; i < g->n; i++) assert(al->goal_team[i] == -1);                            /* scratch cleaned */
    allocator_destroy(al); teams_destroy(tt); graph_free(g);
}

static const Emergency *byid(const Simulation *s, int id) { return &s->inc[id - 1]; }

static void test_priority_vs_fcfs_order(void) {
    Graph *g = make_line(10);
    Scenario *sc = mk_scenario(3, 1, 200);
    set_team(sc, 0, TEAM_AMBULANCE, 0);
    set_inc(sc, 0, CAT_MEDICAL, 0, SEV_MEDIUM, 5, 50, 0.0, 10);       /* occupies the only ambulance until t=10 */
    set_inc(sc, 1, CAT_MEDICAL, 5, SEV_LOW, 1, 0, 1.0, 10);           /* low priority, earlier */
    set_inc(sc, 2, CAT_ACCIDENT, 5, SEV_CRITICAL, 50, 100, 2.0, 10);  /* critical, later */
    Simulation *f = sim_create(g, sc, STRAT_FCFS), *p = sim_create(g, sc, STRAT_PRIORITY);
    sim_run(f, 200, 1); sim_run(p, 200, 1);
    assert(NEAR(byid(f, 1)->assigned, 0) && NEAR(byid(p, 1)->assigned, 0));
    assert(NEAR(byid(f, 2)->assigned, 10) && byid(f, 3)->assigned > byid(f, 2)->assigned);      /* FCFS: #2 first */
    assert(NEAR(byid(p, 3)->assigned, 10) && byid(p, 2)->assigned > byid(p, 3)->assigned);      /* PRIORITY: critical #3 first */
    assert(NEAR(byid(p, 3)->arrived, 10 + 5) && NEAR(byid(p, 3)->completed, 10 + 5 + 10));      /* 5 min drive then 10 min service */
    assert(f->completed == 3 && p->completed == 3);
    sim_destroy(f); sim_destroy(p); scenario_free(sc); graph_free(g);
}

static void test_no_head_of_line_blocking(void) {
    Graph *g = make_line(10);
    Scenario *sc = mk_scenario(3, 2, 200);
    set_team(sc, 0, TEAM_AMBULANCE, 0); set_team(sc, 1, TEAM_FIRE, 9);
    set_inc(sc, 0, CAT_FIRE, 1, SEV_HIGH, 5, 50, 0.0, 10);            /* fire team takes it */
    set_inc(sc, 1, CAT_FIRE, 1, SEV_CRITICAL, 50, 100, 1.0, 10);      /* must wait: only fire team is busy */
    set_inc(sc, 2, CAT_MEDICAL, 3, SEV_LOW, 1, 0, 2.0, 10);           /* ambulance free: must NOT be blocked by #2 */
    for (int st = 0; st < 2; st++) {
        Simulation *s = sim_create(g, sc, (Strategy)st);
        sim_run(s, 200, 1);
        assert(NEAR(byid(s, 3)->assigned, 2.0));                      /* served immediately */
        assert(NEAR(byid(s, 1)->arrived, 8.0));                       /* 8 min from node 9 to node 1 */
        assert(NEAR(byid(s, 2)->assigned, 18.0));                     /* pending retry fires when the fire team frees up */
        assert(s->completed == 3 && maxheap_size(s->pending) == 0);
        sim_destroy(s);
    }
    scenario_free(sc); graph_free(g);
}

static void test_simultaneous_arrivals(void) {
    Graph *g = make_line(6);
    Scenario *sc = mk_scenario(3, 1, 100);
    set_team(sc, 0, TEAM_AMBULANCE, 0);
    set_inc(sc, 0, CAT_MEDICAL, 2, SEV_LOW, 1, 0, 5.0, 5);
    set_inc(sc, 1, CAT_MEDICAL, 2, SEV_CRITICAL, 50, 100, 5.0, 5);
    set_inc(sc, 2, CAT_MEDICAL, 2, SEV_CRITICAL, 50, 100, 5.0, 5);    /* identical to #2: id breaks the tie */
    Simulation *p = sim_create(g, sc, STRAT_PRIORITY), *f = sim_create(g, sc, STRAT_FCFS);
    sim_run(p, 100, 1); sim_run(f, 100, 1);
    assert(byid(p, 2)->assigned < byid(p, 3)->assigned && byid(p, 3)->assigned < byid(p, 1)->assigned);
    assert(byid(f, 1)->assigned < byid(f, 2)->assigned && byid(f, 2)->assigned < byid(f, 3)->assigned);   /* FCFS: id order on equal time */
    sim_destroy(p); sim_destroy(f); scenario_free(sc); graph_free(g);
}

static void test_metrics_manual(void) {
    Graph *g = make_line(10);
    Scenario *sc = mk_scenario(2, 1, 100);
    set_team(sc, 0, TEAM_AMBULANCE, 0);
    set_inc(sc, 0, CAT_MEDICAL, 0, SEV_CRITICAL, 10, 10, 0.0, 10);    /* served at once, completes t=10 */
    set_inc(sc, 1, CAT_POLICE, 3, SEV_HIGH, 10, 10, 20.0, 10);        /* no police unit exists -> stays pending */
    Simulation *s = sim_create(g, sc, STRAT_PRIORITY);
    sim_run(s, 100, 0);
    Metrics m; assert(metrics_compute(s, &m) == 0);
    assert(m.generated == 2 && m.completed == 1 && m.pending == 1 && m.active == 0 && NEAR(m.completion_rate, 0.5));
    assert(NEAR(m.avg_wait, 0) && NEAR(m.avg_response, 0) && NEAR(m.avg_critical_response, 0) && m.n_critical == 1);
    assert(NEAR(m.avg_wait_censored, (0 + 80) / 2.0));                 /* pending incident waited 100-20 */
    assert(NEAR(m.utilization, 10.0 / 100.0) && NEAR(m.team_util[0], 0.1) && NEAR(m.total_dist_m, 0));
    assert(isnan(m.resp_cat[CAT_POLICE]) && isnan(m.resp_sev[SEV_HIGH]) && NEAR(m.resp_cat[CAT_MEDICAL], 0));  /* no samples => NAN */
    assert(m.n_ranked == 1 && m.ranking[0].id == 1);
    /* zero-sample case: nothing ever assigned */
    Metrics z; Scenario *sz = mk_scenario(1, 1, 50);
    set_team(sz, 0, TEAM_FIRE, 0); set_inc(sz, 0, CAT_MEDICAL, 2, SEV_LOW, 1, 1, 3.0, 6);
    Simulation *s2 = sim_create(g, sz, STRAT_FCFS); sim_run(s2, 50, 0);
    assert(metrics_compute(s2, &z) == 0 && z.completed == 0 && isnan(z.avg_wait) && isnan(z.avg_response) && isnan(z.avg_dist_m));
    assert(NEAR(z.completion_rate, 0.0) && NEAR(z.utilization, 0.0));
    /* CSV writing, NA for empty metrics */
    remove("build/rg_results.csv");
    assert(metrics_append_csv("build/rg_results.csv", sz, "FCFS", &z) == 0 && metrics_append_csv("build/rg_results.csv", sc, "PRIORITY", &m) == 0);
    FILE *f = fopen("build/rg_results.csv", "r"); char l1[400], l2[400], l3[400], l4[8];
    assert(fgets(l1, sizeof l1, f) && fgets(l2, sizeof l2, f) && fgets(l3, sizeof l3, f) && !fgets(l4, sizeof l4, f)); fclose(f);
    assert(strncmp(l1, "seed,strategy", 13) == 0 && strstr(l2, "FCFS") && strstr(l2, "NA") && strstr(l3, "PRIORITY") && strstr(l3, "0.5000"));
    metrics_free(&m); metrics_free(&z);
    sim_destroy(s); sim_destroy(s2); scenario_free(sc); scenario_free(sz); graph_free(g);
}

/* Invariants that must hold for ANY seed and either strategy. */
static void check_invariants(const Simulation *s) {
    for (int i = 0; i < s->n_inc; i++) {
        const Emergency *e = &s->inc[i];
        if (e->assigned >= 0) {
            assert(e->assigned >= e->created && e->team_id >= 1);
            const RescueTeam *t = &s->teams->t[e->team_id - 1];
            assert(t->type == team_type_for_category(e->cat));                    /* compatibility */
            assert(s->routes[i].n >= 1 && s->routes[i].nodes[s->routes[i].n - 1] == e->node);   /* route ends at incident */
        }
        if (e->arrived >= 0) assert(e->arrived >= e->assigned);
        if (e->completed >= 0) { assert(NEAR(e->completed, e->arrived + e->service_min)); assert(e->status == ST_COMPLETED); }
        for (int j = 0; j < s->n_inc; j++) {                                      /* a team is never in two jobs at once */
            const Emergency *o = &s->inc[j];
            if (i == j || e->assigned < 0 || o->assigned < 0 || e->team_id != o->team_id) continue;
            double ei = e->completed >= 0 ? e->completed : 1e18, oi = o->completed >= 0 ? o->completed : 1e18;
            assert(e->assigned >= oi - 1e-9 || o->assigned >= ei - 1e-9);
        }
    }
    for (int i = 1; i < s->n_samples; i++) {
        assert(s->samples[i].arrived >= s->samples[i - 1].arrived && s->samples[i].completed >= s->samples[i - 1].completed);
        assert(s->samples[i].pending >= 0 && s->samples[i].active >= 0);
    }
    int busy = 0; for (int i = 0; i < s->teams->n; i++) busy += s->teams->t[i].status != TS_AVAILABLE;
    int active = 0; for (int i = 0; i < s->n_inc; i++) active += (s->inc[i].status == ST_ASSIGNED || s->inc[i].status == ST_AT_SCENE);
    assert(busy == active);                                                        /* busy teams == active incidents */
}

static void test_many_seeds(void) {
    Graph *g = make_grid(20, 20);
    ScenarioConfig cfg = scenario_config_default();
    int prio_better = 0, fcfs_better = 0, tie = 0;
    for (unsigned long long seed = 1; seed <= 30; seed++) {
        Scenario *sc = scenario_generate(g, seed, &cfg);
        Scenario copy = *sc;
        Emergency *inc_copy = malloc((size_t)sc->n_incidents * sizeof(Emergency));
        memcpy(inc_copy, sc->incidents, (size_t)sc->n_incidents * sizeof(Emergency));
        for (int st = 0; st < 2; st++) {
            Simulation *s = sim_create(g, sc, (Strategy)st);
            sim_run(s, sc->horizon_min, 0);
            check_invariants(s);
            Metrics m; assert(metrics_compute(s, &m) == 0);
            assert(m.generated == sc->n_incidents && m.completed + m.pending + m.active == m.generated);
            for (int i = 1; i < m.n_ranked; i++) assert(m.ranking[i - 1].value <= m.ranking[i].value);   /* merge sort order */
            metrics_free(&m); sim_destroy(s);
        }
        Metrics a, b, a2, b2;
        assert(metrics_compare(g, sc, &a, &b) == 0 && metrics_compare(g, sc, &a2, &b2) == 0);
        assert(a.avg_response == a2.avg_response && b.avg_response == b2.avg_response && a.total_dist_m == a2.total_dist_m);   /* repeatable */
        assert(memcmp(inc_copy, sc->incidents, (size_t)sc->n_incidents * sizeof(Emergency)) == 0 && copy.n_incidents == sc->n_incidents);  /* scenario immutable */
        if (!isnan(a.avg_critical_response) && !isnan(b.avg_critical_response)) {
            if (b.avg_critical_response < a.avg_critical_response) prio_better++;
            else if (b.avg_critical_response > a.avg_critical_response) fcfs_better++; else tie++;
        }
        metrics_free(&a); metrics_free(&b); metrics_free(&a2); metrics_free(&b2);
        free(inc_copy); scenario_free(sc);
    }
    printf("  30 seeds, invariants hold. Critical avg response: PRIORITY better %d, FCFS better %d, tie %d (reported, not asserted)\n",
           prio_better, fcfs_better, tie);
    graph_free(g);
}

int main(void) {
    test_priority_and_compat(); test_scenario_determinism(); test_allocator();
    test_priority_vs_fcfs_order(); test_no_head_of_line_blocking(); test_simultaneous_arrivals();
    test_metrics_manual(); test_many_seeds();
    puts("test_simulation OK");
    return 0;
}
