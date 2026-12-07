/* metrics.h - every figure is computed from simulation timestamps. NAN means "no observations" (not zero). */
#ifndef METRICS_H
#define METRICS_H
#include <math.h>
#include "simulation.h"
#include "mergesort.h"

#define WAIT_BUCKETS 6   /* <5, 5-10, 10-20, 20-40, 40-80, >=80 minutes */
typedef struct {
    int generated, completed, pending, active;   /* generated = incidents that arrived by the end time */
    double completion_rate;                      /* completed / generated */
    double avg_wait, avg_response, avg_critical_response;   /* over incidents that have been assigned / reached */
    int n_wait, n_response, n_critical;
    double avg_wait_censored;                    /* all generated; unassigned ones count (end - created) */
    double total_dist_m, avg_dist_m; int n_routes;
    double utilization;                          /* sum busy / (teams * end time) */
    double resp_cat[NUM_CATEGORIES]; int n_resp_cat[NUM_CATEGORIES];
    double resp_sev[NUM_SEVERITIES]; int n_resp_sev[NUM_SEVERITIES];
    int n_teams; double team_util[MAX_TEAMS], team_dist_m[MAX_TEAMS]; int team_jobs[MAX_TEAMS];
    int wait_hist[WAIT_BUCKETS];
    double end_time;
    RankItem *ranking; int n_ranked;             /* incidents by response time, ascending (merge sort) */
} Metrics;

int  metrics_compute(const Simulation *s, Metrics *m);
void metrics_free(Metrics *m);
/* Runs FCFS then PRIORITY on the same immutable scenario. */
int  metrics_compare(const Graph *g, const Scenario *sc, Metrics *fcfs, Metrics *prio);
int  metrics_append_csv(const char *path, const Scenario *sc, const char *strategy, const Metrics *m);
#endif
