#define _POSIX_C_SOURCE 200809L
/* json.c - turns real engine state into JSON lines for the Node server / browser. */
#include "json.h"
#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

void buf_init(Buf *b) { b->s = malloc(4096); b->cap = 4096; b->len = 0; b->oom = (b->s == NULL); if (b->s) b->s[0] = 0; }
void buf_free(Buf *b) { free(b->s); b->s = NULL; b->len = b->cap = 0; }
static int buf_reserve(Buf *b, size_t extra) {
    if (b->oom) return 0;
    if (b->len + extra + 1 > b->cap) {
        size_t nc = b->cap * 2; while (nc < b->len + extra + 1) nc *= 2;
        char *n = realloc(b->s, nc);
        if (!n) { b->oom = 1; return 0; }
        b->s = n; b->cap = nc;
    }
    return 1;
}
void buf_printf(Buf *b, const char *fmt, ...) {
    va_list ap, ap2; va_start(ap, fmt); va_copy(ap2, ap);
    int need = vsnprintf(NULL, 0, fmt, ap); va_end(ap);
    if (need > 0 && buf_reserve(b, (size_t)need)) { vsnprintf(b->s + b->len, (size_t)need + 1, fmt, ap2); b->len += (size_t)need; }
    va_end(ap2);
}
void buf_num(Buf *b, double v) { if (isnan(v) || isinf(v)) buf_printf(b, "null"); else buf_printf(b, "%.4f", v); }
static void buf_time(Buf *b, double v) { if (v < 0) buf_printf(b, "null"); else buf_num(b, v); }
void buf_str(Buf *b, const char *s) {
    buf_printf(b, "\"");
    for (; *s; s++) {
        unsigned char c = (unsigned char)*s;
        if (c == '"') buf_printf(b, "\\\""); else if (c == '\\') buf_printf(b, "\\\\");
        else if (c < 0x20) buf_printf(b, "\\u%04x", c); else buf_printf(b, "%c", c);
    }
    buf_printf(b, "\"");
}
static char *buf_take(Buf *b) { if (b->oom) { buf_free(b); return NULL; } char *s = b->s; b->s = NULL; return s; }
static void arr_d(Buf *b, const double *v, int n) { buf_printf(b, "["); for (int i = 0; i < n; i++) { if (i) buf_printf(b, ","); buf_num(b, v[i]); } buf_printf(b, "]"); }
static void arr_i(Buf *b, const int *v, int n) { buf_printf(b, "["); for (int i = 0; i < n; i++) { if (i) buf_printf(b, ","); buf_printf(b, "%d", v[i]); } buf_printf(b, "]"); }

void json_metrics(Buf *b, const Metrics *m) {
    buf_printf(b, "{\"generated\":%d,\"completed\":%d,\"pending\":%d,\"active\":%d,\"completion_rate\":", m->generated, m->completed, m->pending, m->active);
    buf_num(b, m->completion_rate);
    buf_printf(b, ",\"avg_wait\":"); buf_num(b, m->avg_wait);
    buf_printf(b, ",\"avg_response\":"); buf_num(b, m->avg_response);
    buf_printf(b, ",\"avg_critical_response\":"); buf_num(b, m->avg_critical_response);
    buf_printf(b, ",\"avg_wait_incl_pending\":"); buf_num(b, m->avg_wait_censored);
    buf_printf(b, ",\"total_dist_m\":"); buf_num(b, m->total_dist_m);
    buf_printf(b, ",\"avg_dist_m\":"); buf_num(b, m->avg_dist_m);
    buf_printf(b, ",\"utilization\":"); buf_num(b, m->utilization);
    buf_printf(b, ",\"n_wait\":%d,\"n_response\":%d,\"n_critical\":%d,\"end_time\":", m->n_wait, m->n_response, m->n_critical); buf_num(b, m->end_time);
    buf_printf(b, ",\"resp_by_category\":"); arr_d(b, m->resp_cat, NUM_CATEGORIES);
    buf_printf(b, ",\"n_resp_by_category\":"); arr_i(b, m->n_resp_cat, NUM_CATEGORIES);
    buf_printf(b, ",\"resp_by_severity\":"); arr_d(b, m->resp_sev, NUM_SEVERITIES);
    buf_printf(b, ",\"n_resp_by_severity\":"); arr_i(b, m->n_resp_sev, NUM_SEVERITIES);
    buf_printf(b, ",\"team_util\":"); arr_d(b, m->team_util, m->n_teams);
    buf_printf(b, ",\"team_dist_m\":"); arr_d(b, m->team_dist_m, m->n_teams);
    buf_printf(b, ",\"team_jobs\":"); arr_i(b, m->team_jobs, m->n_teams);
    buf_printf(b, ",\"wait_hist\":"); arr_i(b, m->wait_hist, WAIT_BUCKETS);
    buf_printf(b, ",\"ranking\":[");                                   /* merge-sorted by response time */
    for (int i = 0; i < m->n_ranked; i++) { buf_printf(b, "%s[%d,", i ? "," : "", m->ranking[i].id); buf_num(b, m->ranking[i].value); buf_printf(b, "]"); }
    buf_printf(b, "]}");
}

char *json_comparison(const Scenario *sc, const Metrics *a, const Metrics *p) {
    Buf b; buf_init(&b);
    buf_printf(&b, "{\"type\":\"comparison\",\"seed\":%llu,\"incidents\":%d,\"teams\":%d,\"horizon\":", sc->seed, sc->n_incidents, sc->n_teams);
    buf_num(&b, sc->horizon_min);
    buf_printf(&b, ",\"fcfs\":"); json_metrics(&b, a);
    buf_printf(&b, ",\"priority\":"); json_metrics(&b, p);
    buf_printf(&b, "}");
    return buf_take(&b);
}

char *json_hello(const Graph *kept, int raw_nodes, int n_components, const int *sizes, int n_sizes) {
    Buf b; buf_init(&b);
    buf_printf(&b, "{\"type\":\"hello\",\"graph\":{\"nodes_loaded\":%d,\"nodes_kept\":%d,\"nodes_dropped\":%d,\"directed_edges\":%lld,"
                   "\"components\":%d,\"largest_sizes\":", raw_nodes, kept->n, raw_nodes - kept->n, kept->m, n_components);
    arr_i(&b, sizes, n_sizes);
    double minlat = 90, maxlat = -90, minlon = 180, maxlon = -180;
    for (int i = 0; i < kept->n; i++) {
        double la = kept->nodes[i].lat, lo = kept->nodes[i].lon;
        if (la < minlat) minlat = la;
        if (la > maxlat) maxlat = la;
        if (lo < minlon) minlon = lo;
        if (lo > maxlon) maxlon = lo;
    }
    buf_printf(&b, ",\"bounds\":[[%.6f,%.6f],[%.6f,%.6f]]}}", minlat, minlon, maxlat, maxlon);
    return buf_take(&b);
}

/* ---------------- live snapshot ---------------- */
static double edge_dist(const Graph *g, int u, int v) {          /* shortest-time parallel edge, as Dijkstra chose */
    double best_t = 1e300, d = 0;
    for (Edge *e = g->nodes[u].head; e; e = e->next) if (e->to == v && e->time_s < best_t) { best_t = e->time_s; d = e->dist_m; }
    return d;
}

static void put_incident(Buf *b, const Simulation *s, const Emergency *e) {
    const char *team = e->team_id ? s->teams->t[e->team_id - 1].label : "";
    buf_printf(b, "{\"id\":%d,\"cat\":%d,\"cat_name\":\"%s\",\"sev\":%d,\"sev_name\":\"%s\",\"node\":%d,\"lat\":%.6f,\"lon\":%.6f,\"people\":%d,"
                  "\"S\":%d,\"A\":", e->id, e->cat, category_name(e->cat), e->sev, severity_name(e->sev), e->node, e->lat, e->lon, e->people, severity_score(e->sev));
    buf_num(b, people_score(e->people));
    buf_printf(b, ",\"T\":"); buf_num(b, e->time_sens);
    buf_printf(b, ",\"priority\":"); buf_num(b, e->priority);
    buf_printf(b, ",\"status\":%d,\"status_name\":\"%s\",\"created\":", e->status, status_name(e->status)); buf_num(b, e->created);
    buf_printf(b, ",\"assigned\":"); buf_time(b, e->assigned);
    buf_printf(b, ",\"arrived\":"); buf_time(b, e->arrived);
    buf_printf(b, ",\"completed\":"); buf_time(b, e->completed);
    buf_printf(b, ",\"service_min\":"); buf_num(b, e->service_min);
    buf_printf(b, ",\"team_id\":%d,\"team\":\"%s\"}", e->team_id, team);
}

char *json_snapshot(Live *l) {
    Buf b; buf_init(&b);
    const double now = live_clock(l);
    const int paused = live_is_paused(l), finished = live_is_finished(l);
    double speed = l->speed;

    Simulation *s = l->sim; const Graph *g = l->g;
    int free_teams = 0;

    for (int i = 0; i < s->teams->n; i++) free_teams += s->teams->t[i].status == TS_AVAILABLE;

    buf_printf(&b, "{\"type\":\"snapshot\",\"state\":\"%s\",\"clock\":", finished ? "finished" : paused ? "paused" : "running");
    buf_num(&b, now);
    buf_printf(&b, ",\"speed\":"); buf_num(&b, speed);
    buf_printf(&b, ",\"horizon\":"); buf_num(&b, l->sc->horizon_min);
    buf_printf(&b, ",\"strategy\":\"%s\",\"seed\":%llu,\"total_incidents\":%d,", strategy_name(l->strat), l->sc->seed, s->n_inc);
    int pend = maxheap_size(s->pending);
    buf_printf(&b, "\"counts\":{\"generated\":%d,\"pending\":%d,\"active\":%d,\"completed\":%d,\"teams_free\":%d,\"teams_total\":%d},",
               s->arrived, pend, s->arrived - s->completed - pend, s->completed, free_teams, s->teams->n);

    buf_printf(&b, "\"incidents\":[");
    int first = 1;
    for (int i = 0; i < s->n_inc; i++) {
        if (s->inc[i].status == ST_NOT_ARRIVED) continue;
        if (!first) buf_printf(&b, ",");
        first = 0;
        put_incident(&b, s, &s->inc[i]);
    }
    buf_printf(&b, "],\"teams\":[");
    for (int i = 0; i < s->teams->n; i++) {
        const RescueTeam *t = &s->teams->t[i];
        buf_printf(&b, "%s{\"id\":%d,\"label\":\"%s\",\"type\":%d,\"type_name\":\"%s\",\"status\":%d,\"status_name\":\"%s\",\"node\":%d,"
                       "\"lat\":%.6f,\"lon\":%.6f,\"incident_id\":%d,\"jobs\":%d}", i ? "," : "", t->id, t->label, t->type, team_type_name(t->type),
                   t->status, team_status_name(t->status), t->node, g->nodes[t->node].lat, g->nodes[t->node].lon, t->incident_id, t->completed_jobs);
    }
    /* routes of vehicles currently driving: the engine supplies coordinates, per-segment metres, start time, duration */
    buf_printf(&b, "],\"routes\":[");
    first = 1;
    for (int i = 0; i < s->n_inc; i++) {
        const Emergency *e = &s->inc[i];
        if (e->status != ST_ASSIGNED) continue;
        const Route *r = &s->routes[i];
        if (!first) buf_printf(&b, ",");
        first = 0;
        buf_printf(&b, "{\"incident_id\":%d,\"team_id\":%d,\"team\":\"%s\",\"start\":", e->id, r->team_id, s->teams->t[r->team_id - 1].label);
        buf_num(&b, r->start_min); buf_printf(&b, ",\"time_min\":"); buf_num(&b, r->time_min);
        buf_printf(&b, ",\"dist_m\":"); buf_num(&b, r->dist_m);
        buf_printf(&b, ",\"candidates\":%d,\"visited\":%d,\"coords\":[", r->candidates, r->visited);
        for (int k = 0; k < r->n; k++) buf_printf(&b, "%s[%.6f,%.6f]", k ? "," : "", g->nodes[r->nodes[k]].lat, g->nodes[r->nodes[k]].lon);
        buf_printf(&b, "],\"seg_m\":[");
        for (int k = 0; k + 1 < r->n; k++) { if (k) buf_printf(&b, ","); buf_num(&b, edge_dist(g, r->nodes[k], r->nodes[k + 1])); }
        buf_printf(&b, "]}");
    }


    /* ---- data-structure state ---- */
    buf_printf(&b, "],\"dsa\":{\"maxheap\":[");
    for (int i = 0; i < maxheap_size(s->pending); i++) {
        const PQItem *p = maxheap_at(s->pending, i);
        buf_printf(&b, "%s{\"id\":%d,\"key\":", i ? "," : "", p->id); buf_num(&b, p->priority);
        buf_printf(&b, ",\"created\":"); buf_num(&b, p->created_at); buf_printf(&b, "}");
    }
    buf_printf(&b, "],\"minheap\":[");
    for (int i = 0; i < s->events->size; i++) {
        const HeapItem *h = &s->events->a[i]; const SimEvent *ev = &s->ev[h->value];
        buf_printf(&b, "%s{\"time\":", i ? "," : ""); buf_num(&b, ev->time);
        buf_printf(&b, ",\"type\":%d,\"incident\":%d}", ev->type, ev->incident_id);
    }
    buf_printf(&b, "],\"hashmap\":{\"nbuckets\":%d,\"count\":%d,\"collisions\":%d,\"buckets\":[", s->inc_map->nbuckets, s->inc_map->count, hashmap_collisions(s->inc_map));
    first = 1;
    for (int k = 0; k < s->inc_map->nbuckets; k++) {
        const HNode *n = hashmap_bucket_head(s->inc_map, k);
        if (!n) continue;
        if (!first) buf_printf(&b, ",");
        first = 0;
        buf_printf(&b, "{\"b\":%d,\"keys\":[", k);
        for (int c = 0; n; n = n->next, c++) buf_printf(&b, "%s%lld", c ? "," : "", n->key);
        buf_printf(&b, "]}");
    }
    buf_printf(&b, "]},\"log\":{\"total\":%d,\"recent\":[", log_count(s->log));
    int skip = log_count(s->log) > 25 ? log_count(s->log) - 25 : 0, idx = 0; first = 1;
    for (const LogNode *n = s->log->head; n; n = n->next, idx++) {
        if (idx < skip) continue;
        if (!first) buf_printf(&b, ",");
        first = 0;
        buf_printf(&b, "{\"t\":"); buf_num(&b, n->e.time_min);
        buf_printf(&b, ",\"kind\":%d,\"incident\":%d,\"team\":%d,\"msg\":", n->e.kind, n->e.incident_id, n->e.team_id); buf_str(&b, n->e.msg); buf_printf(&b, "}");
    }
    buf_printf(&b, "]},\"dijkstra\":");
    if (s->last_assign_idx < 0) buf_printf(&b, "null");
    else {
        const Route *r = &s->routes[s->last_assign_idx]; const Emergency *e = &s->inc[s->last_assign_idx];
        buf_printf(&b, "{\"seq\":%d,\"incident_id\":%d,\"team\":\"%s\",\"visited\":%d,\"candidates\":%d,\"time_min\":", s->assign_seq, e->id,
                   s->teams->t[r->team_id - 1].label, r->visit_len, r->candidates);
        buf_num(&b, r->time_min); buf_printf(&b, ",\"dist_m\":"); buf_num(&b, r->dist_m);
        buf_printf(&b, ",\"path_len\":%d,\"push_order\":[", r->n);                  /* stack: parent chain is pushed team -> incident ... */
        for (int k = 0; k < r->n && k < 14; k++) buf_printf(&b, "%s%lld", k ? "," : "", g->nodes[r->nodes[k]].osm_id);
        buf_printf(&b, "],\"pop_order\":[");                                         /* ... and popped incident -> team */
        for (int k = 0; k < r->n && k < 14; k++) buf_printf(&b, "%s%lld", k ? "," : "", g->nodes[r->nodes[r->n - 1 - k]].osm_id);
        buf_printf(&b, "]");
        if (l->dijkstra_seq_sent != s->assign_seq) {                                 /* heavy payload: send once per search */
            int stride = r->visit_len / 400 + 1; first = 1;
            buf_printf(&b, ",\"visited_nodes\":[");
            for (int k = 0; k < r->visit_len; k += stride) { buf_printf(&b, "%s[%.6f,%.6f]", first ? "" : ",", g->nodes[r->visit_order[k]].lat, g->nodes[r->visit_order[k]].lon); first = 0; }
            buf_printf(&b, "],\"visited_stride\":%d", stride);
            l->dijkstra_seq_sent = s->assign_seq;
        }
        buf_printf(&b, "}");
    }

    /* circular queue snapshot */

    const CircularQueue *q = s->incoming;
    buf_printf(&b, ",\"queue\":{\"cap\":%d,\"count\":%d,\"front\":%d,\"rear\":%d,\"max_occupancy\":%d,\"slots\":[", q->cap, q->count, q->front, q->rear, s->max_occupancy);
    for (int i = 0; i < q->cap; i++) { if (i) buf_printf(&b, ","); if (q->buf[i]) buf_printf(&b, "%d", ((Emergency *)q->buf[i])->id); else buf_printf(&b, "null"); }
    buf_printf(&b, "]}");


    /* live metrics, merge-sorted ranking, and chart series */
    Metrics m; int have_m = (metrics_compute(s, &m) == 0);
    buf_printf(&b, "},\"metrics\":"); if (have_m) { json_metrics(&b, &m); metrics_free(&m); } else buf_printf(&b, "null");
    buf_printf(&b, ",\"series\":[");
    int from = s->n_samples > 400 ? s->n_samples - 400 : 0;
    for (int i = from; i < s->n_samples; i++) {
        const Sample *sm = &s->samples[i];
        buf_printf(&b, "%s[", i > from ? "," : ""); buf_num(&b, sm->t); buf_printf(&b, ",%d,%d,%d,%d]", sm->arrived, sm->completed, sm->pending, sm->active);
    }


    buf_printf(&b, "]}");
    return buf_take(&b);
}
