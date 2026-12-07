#define _POSIX_C_SOURCE 200809L
/* main.c - engine entry point.
 *   compare : single-thread deterministic FCFS vs PRIORITY, prints a table, appends results.csv
 *   serve   : long-running process; reads commands on stdin, writes one JSON object per line on stdout
 *             (this is what the Node server talks to). */
#include "json.h"
#include "threads.h"
#include "metrics.h"
#include <signal.h>
#ifdef _WIN32
#include <windows.h>
#else
#include <poll.h>
#include <unistd.h>
#endif
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

static void cell(char *buf, size_t n, double v, const char *unit) {
    if (isnan(v)) snprintf(buf, n, "n/a");
    else if (unit[0] == '#') snprintf(buf, n, "%.0f", v);          /* '#' = whole-number count */
    else snprintf(buf, n, "%.2f%s", v, unit);
}
/* prints one comparison row; '*' marks the better side (lower_is_better selects the direction) */
static void row(const char *name, double a, double b, int lower_is_better, const char *unit) {
    char sa[32], sb[32]; cell(sa, sizeof sa, a, unit); cell(sb, sizeof sb, b, unit);
    int mark_a = 0, mark_b = 0;
    if (!isnan(a) && !isnan(b) && a != b) { int a_better = lower_is_better ? a < b : a > b; mark_a = a_better; mark_b = !a_better; }
    printf("  %-34s %12s%c %12s%c\n", name, sa, mark_a ? '*' : ' ', sb, mark_b ? '*' : ' ');
}


static volatile sig_atomic_t g_quit = 0;
static void on_signal(int sig) { (void)sig; g_quit = 1; }

static void emit(char *line) {                       /* takes ownership of a malloc'd JSON string */
    if (!line) { fputs("{\"type\":\"error\",\"message\":\"out of memory\"}\n", stdout); fflush(stdout); return; }
    fputs(line, stdout); fputc('\n', stdout); fflush(stdout); free(line);
}
static void emit_msg(const char *type, const char *key, const char *val) {
    Buf b; buf_init(&b);
    buf_printf(&b, "{\"type\":\"%s\",\"%s\":", type, key); buf_str(&b, val); buf_printf(&b, "}");
    emit(b.s);
}

static int serve(const char *nodes, const char *edges, const char *results) {
    char err[256];
    Graph *raw = graph_load_csv(nodes, edges, err, sizeof err);
    if (!raw) { emit_msg("fatal", "message", err); return 1; }
    int *comp = malloc((size_t)raw->n * sizeof(int)), *sizes = NULL;
    int ncomp = bfs_label_components(raw, comp, &sizes);
    Graph *g = graph_largest_component(raw, NULL);
    if (!g || ncomp < 0) { emit_msg("fatal", "message", "graph processing failed"); return 1; }
    int top[5], nt = 0;                                 /* five largest component sizes, for the BFS panel */
    for (int k = 0; k < 5 && k < ncomp; k++) {
        int best = -1;
        for (int c = 0; c < ncomp; c++) { int used = 0; for (int j = 0; j < nt; j++) used |= (top[j] == -(c + 1)); if (!used && (best < 0 || sizes[c] > sizes[best])) best = c; }
        top[nt++] = -(best + 1);
    }
    for (int j = 0; j < nt; j++) top[j] = sizes[-top[j] - 1];
    emit(json_hello(g, raw->n, ncomp, top, nt));
    graph_free(raw); free(comp); free(sizes);

    signal(SIGINT,on_signal); signal(SIGTERM,on_signal);
#ifndef _WIN32
    signal(SIGPIPE,SIG_IGN);
#endif
    setvbuf(stdin,NULL,_IONBF,0);

    Live *live = NULL; Scenario *sc = NULL; int sent_final = 0;
    char line[256];
    while (!g_quit) {
        int pr=0;
#ifdef _WIN32
        DWORD avail=0;
        if(!PeekNamedPipe(GetStdHandle(STD_INPUT_HANDLE),NULL,0,NULL,&avail,NULL)) break;
        if(avail)pr=1; else Sleep(100);
#else
        struct pollfd pf = { 0, POLLIN, 0 };
        pr = poll(&pf, 1, 100);
#endif
        if(live)live_tick(live);
        if (pr > 0) {
            if (!fgets(line, sizeof line, stdin)) break;                    /* parent closed the pipe: shut down */
            char cmd[32] = ""; unsigned long long seed = 0; double speed = 0; char strat[16] = "priority"; int nin = 0;
            nin = sscanf(line, "%31s %llu %lf %15s", cmd, &seed, &speed, strat);
            if (nin < 1) continue;
            if (!strcmp(cmd, "start")) {
                if (live) { emit_msg("error", "message", "a simulation is already running - send reset first"); continue; }
                if (nin < 4) { snprintf(strat, sizeof strat, "priority"); if (nin < 3) speed = 20; }
                ScenarioConfig cfg = scenario_config_default();
                sc = scenario_generate(g, seed, &cfg);
                live = sc ? live_create(g, sc, !strcmp(strat, "fcfs") ? STRAT_FCFS : STRAT_PRIORITY, speed, results) : NULL;
                if (!live || live_start(live) != 0) { emit_msg("error", "message", "could not start simulation"); live_destroy(live); scenario_free(sc); live = NULL; sc = NULL; continue; }
                sent_final = 0; emit_msg("ack", "cmd", "start");
            } else if (!strcmp(cmd, "team")) {
                int id, ty, node, av; char extra;
                int rc = -1;
                if (live && !live->finished && sscanf(line, "%*s %d %d %d %d %c", &id, &ty, &node, &av, &extra) == 4)
                    rc = sim_manage_team(live->sim, id, ty, node, av);
                Buf b; buf_init(&b);
                buf_printf(&b, "{\"type\":\"team_result\",\"ok\":%s,\"id\":%d,\"error\":", rc > 0 ? "true" : "false", rc);
                buf_str(&b, rc > 0 ? "" : rc == -2 ? "Fleet limit reached or allocation failed" : rc == -3 ? "Team is busy or no longer exists" : "Start a simulation and enter a valid road node and team type");
                buf_printf(&b, "}"); emit(b.s);
            } else if (!strcmp(cmd, "pause") && live) { live_pause(live); emit_msg("ack", "cmd", "pause"); sent_final = 0; }
            else if (!strcmp(cmd, "resume") && live) { live_resume(live); emit_msg("ack", "cmd", "resume"); sent_final = 0; }
            else if (!strcmp(cmd, "speed") && live && nin >= 2) { live_set_speed(live, (double)seed); emit_msg("ack", "cmd", "speed"); }
            else if (!strcmp(cmd, "reset")) { live_destroy(live); scenario_free(sc); live = NULL; sc = NULL; emit_msg("ack", "cmd", "reset"); }
            else if (!strcmp(cmd, "compare")) {
                ScenarioConfig cfg = scenario_config_default();
                Scenario *cs = scenario_generate(g, seed, &cfg); Metrics a, b;
                if (cs && metrics_compare(g, cs, &a, &b) == 0) {
                    metrics_append_csv(results, cs, "FCFS", &a); metrics_append_csv(results, cs, "PRIORITY", &b);
                    emit(json_comparison(cs, &a, &b)); metrics_free(&a); metrics_free(&b);
                } else emit_msg("error", "message", "comparison failed");
                scenario_free(cs);
            } else if (!strcmp(cmd, "quit")) break;
            else emit_msg("error", "message", "unknown command or no simulation running");
            if (live) emit(json_snapshot(live));
        } else if (live && !g_quit) {
            int fin = live_is_finished(live);
            if (!fin || !sent_final) { emit(json_snapshot(live)); if (fin) sent_final = 1; }
        }
    }
    live_destroy(live); scenario_free(sc); graph_free(g);                   /* release simulation */
    return 0;
}

int main(int argc, char **argv) {
    const char *nodes = "data/nodes.csv", *edges = "data/edges.csv", *results = "data/results.csv";
    unsigned long long seed = 42;
    ScenarioConfig cfg = scenario_config_default();
    int serve_mode = argc >= 2 && strcmp(argv[1], "serve") == 0;
    if (argc < 2 || (strcmp(argv[1], "compare") != 0 && !serve_mode)) {
        fprintf(stderr, "usage: %s compare|serve [--nodes f] [--edges f] [--results f] [--seed N] [--incidents N] [--horizon MIN]\n", argv[0]);
        return 2;
    }
    for (int i = 2; i + 1 < argc; i += 2) {
        if (!strcmp(argv[i], "--nodes")) nodes = argv[i + 1];
        else if (!strcmp(argv[i], "--edges")) edges = argv[i + 1];
        else if (!strcmp(argv[i], "--results")) results = argv[i + 1];
        else if (!strcmp(argv[i], "--seed")) seed = strtoull(argv[i + 1], NULL, 10);
        else if (!strcmp(argv[i], "--incidents")) cfg.target_incidents = atoi(argv[i + 1]);
        else if (!strcmp(argv[i], "--horizon")) cfg.horizon_min = atof(argv[i + 1]);
        else { fprintf(stderr, "unknown option %s\n", argv[i]); return 2; }
    }
    if (serve_mode) return serve(nodes, edges, results);
    char err[256];
    Graph *raw = graph_load_csv(nodes, edges, err, sizeof err);
    if (!raw) { fprintf(stderr, "ERROR: %s\n(run npm run setup to download the Bengaluru road data)\n", err); return 1; }
    Graph *g = graph_largest_component(raw, NULL);          /* BFS: keep the largest connected part */
    fprintf(stderr, "graph: %d nodes loaded, %d kept in largest component (%lld directed edges)\n", raw->n, g->n, g->m);
    graph_free(raw);

    Scenario *sc = scenario_generate(g, seed, &cfg);
    if (!sc) { fprintf(stderr, "ERROR: could not generate scenario\n"); return 1; }
    Metrics a, b;
    if (metrics_compare(g, sc, &a, &b) != 0) { fprintf(stderr, "ERROR: simulation failed\n"); return 1; }

    printf("Seed %llu | %d incidents | %d teams | horizon %.0f min   (* = better)\n", seed, sc->n_incidents, sc->n_teams, sc->horizon_min);
    printf("  %-34s %13s %13s\n", "Metric", "FCFS", "PRIORITY");
    row("Avg waiting time (assigned)", a.avg_wait, b.avg_wait, 1, " min");
    row("Avg waiting incl. still pending", a.avg_wait_censored, b.avg_wait_censored, 1, " min");
    row("Avg response time (arrived)", a.avg_response, b.avg_response, 1, " min");
    row("Avg CRITICAL response time", a.avg_critical_response, b.avg_critical_response, 1, " min");
    row("Total travel distance", a.total_dist_m / 1000, b.total_dist_m / 1000, 1, " km");
    row("Completed", a.completed, b.completed, 0, "#");
    row("Pending at end", a.pending, b.pending, 1, "#");
    row("Active at end", a.active, b.active, 1, "#");
    row("Completion rate", a.completion_rate, b.completion_rate, 0, "");
    row("Team utilization", a.utilization, b.utilization, 0, "");
    metrics_append_csv(results, sc, "FCFS", &a);
    metrics_append_csv(results, sc, "PRIORITY", &b);
    printf("Results appended to %s\n", results);
    metrics_free(&a); metrics_free(&b); scenario_free(sc); graph_free(g);
    return 0;
}
