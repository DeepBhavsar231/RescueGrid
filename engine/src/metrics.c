/* metrics.c - all numbers derive from incident timestamps. Averages over zero samples are NAN, not 0. */
#include "metrics.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static double ratio(double sum, int n) { return n > 0 ? sum / n : NAN; }

int metrics_compute(const Simulation *s, Metrics *m) {
    memset(m, 0, sizeof *m);
    m->end_time = s->clock; m->n_teams = s->teams->n;
    double sw = 0, sr = 0, sc = 0, scen = 0, sd = 0, busy[MAX_TEAMS] = {0};
    double rc[NUM_CATEGORIES] = {0}, rs[NUM_SEVERITIES] = {0};
    m->ranking = malloc((size_t)(s->n_inc ? s->n_inc : 1) * sizeof(RankItem));
    if (!m->ranking) return -1;
    static const double edges[WAIT_BUCKETS - 1] = {5, 10, 20, 40, 80};

    for (int i = 0; i < s->n_inc; i++) {
        const Emergency *e = &s->inc[i];
        if (e->status == ST_NOT_ARRIVED) continue;
        m->generated++;
        if (e->status == ST_PENDING) m->pending++;
        else if (e->status == ST_COMPLETED) m->completed++;
        else m->active++;

        if (e->assigned >= 0) {
            double w = e->assigned - e->created;
            sw += w; m->n_wait++; scen += w;
            int b = 0; while (b < WAIT_BUCKETS - 1 && w >= edges[b]) b++;
            m->wait_hist[b]++;
            const Route *r = &s->routes[i];
            sd += r->dist_m; m->n_routes++;
            int ti = e->team_id - 1;
            double end = e->completed >= 0 ? e->completed : s->clock;
            if (end > s->clock) end = s->clock;
            if (end > e->assigned) busy[ti] += end - e->assigned;
            m->team_dist_m[ti] += r->dist_m; m->team_jobs[ti] += (e->completed >= 0);
        } else scen += s->clock - e->created;                      /* still waiting: censored at end time */

        if (e->arrived >= 0) {
            double rt = e->arrived - e->created;
            sr += rt; m->n_response++;
            rc[e->cat] += rt; m->n_resp_cat[e->cat]++;
            rs[e->sev] += rt; m->n_resp_sev[e->sev]++;
            if (e->sev == SEV_CRITICAL) { sc += rt; m->n_critical++; }
            m->ranking[m->n_ranked].id = e->id; m->ranking[m->n_ranked].value = rt; m->n_ranked++;
        }
    }
    m->completion_rate = ratio(m->completed, m->generated);
    m->avg_wait = ratio(sw, m->n_wait); m->avg_response = ratio(sr, m->n_response);
    m->avg_critical_response = ratio(sc, m->n_critical);
    m->avg_wait_censored = ratio(scen, m->generated);
    m->total_dist_m = sd; m->avg_dist_m = ratio(sd, m->n_routes);
    for (int c = 0; c < NUM_CATEGORIES; c++) m->resp_cat[c] = ratio(rc[c], m->n_resp_cat[c]);
    for (int v = 0; v < NUM_SEVERITIES; v++) m->resp_sev[v] = ratio(rs[v], m->n_resp_sev[v]);
    double tb = 0, capacity = 0;
    for (int t = 0; t < m->n_teams; t++) {
        double duration = s->clock - s->teams->t[t].joined_min;
        m->team_util[t] = duration > 0 ? busy[t] / duration : NAN;
        capacity += duration;
        tb += busy[t];
    }
    m->utilization = capacity > 0 ? tb / capacity : NAN;
    return merge_sort_rank(m->ranking, (size_t)m->n_ranked);      /* rank by response time */
}
void metrics_free(Metrics *m) { free(m->ranking); m->ranking = NULL; }

int metrics_compare(const Graph *g, const Scenario *sc, Metrics *fcfs, Metrics *prio) {
    Metrics *out[2] = { fcfs, prio };
    Strategy st[2] = { STRAT_FCFS, STRAT_PRIORITY };
    for (int i = 0; i < 2; i++) {
        Simulation *s = sim_create(g, sc, st[i]);          /* fresh teams, same immutable scenario */
        if (!s) return -1;
        sim_run(s, sc->horizon_min, 0);
        int rc = metrics_compute(s, out[i]);
        sim_destroy(s);
        if (rc != 0) return -1;
    }
    return 0;
}

static void num(FILE *f, double v) { if (isnan(v)) fputs("NA", f); else fprintf(f, "%.4f", v); }

int metrics_append_csv(const char *path, const Scenario *sc, const char *strategy, const Metrics *m) {
    FILE *chk = fopen(path, "r");
    int need_header = 1;
    if (chk) { fseek(chk, 0, SEEK_END); need_header = (ftell(chk) == 0); fclose(chk); }
    FILE *f = fopen(path, "a");
    if (!f) return -1;
    if (need_header)
        fputs("seed,strategy,teams,horizon_min,generated,completed,pending,active,completion_rate,"
              "avg_wait_min,avg_response_min,avg_critical_response_min,avg_wait_incl_pending_min,"
              "total_dist_km,avg_dist_km,utilization\n", f);
    fprintf(f, "%llu,%s,%d,%.1f,%d,%d,%d,%d,", sc->seed, strategy, m->n_teams, sc->horizon_min,
            m->generated, m->completed, m->pending, m->active);
    double v[] = { m->completion_rate, m->avg_wait, m->avg_response, m->avg_critical_response,
                   m->avg_wait_censored, m->total_dist_m / 1000.0, m->avg_dist_m / 1000.0, m->utilization };
    for (int i = 0; i < 8; i++) { num(f, v[i]); fputc(i < 7 ? ',' : '\n', f); }
    return fclose(f);
}
