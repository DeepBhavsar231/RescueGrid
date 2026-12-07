#define _POSIX_C_SOURCE 200809L
#include <assert.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include "testgraph.h"
#include "json.h"

/* Minimal structural validator: balanced {} [], valid string escapes, no control chars outside strings. */
static int json_balanced(const char *s) {
    char stack[256]; int top = 0, in_str = 0;
    for (const char *p = s; *p; p++) {
        unsigned char c = (unsigned char)*p;
        if (in_str) { if (c == '\\') { p++; if (!*p) return 0; } else if (c == '"') in_str = 0; else if (c < 0x20) return 0; continue; }
        if (c == '"') in_str = 1;
        else if (c == '{' || c == '[') { if (top >= 256) return 0; stack[top++] = (char)c; }
        else if (c == '}') { if (!top || stack[--top] != '{') return 0; }
        else if (c == ']') { if (!top || stack[--top] != '[') return 0; }
        else if (c == '\n') return 0;                         /* one object per line */
    }
    return top == 0 && !in_str;
}
static int has_bad_number(const char *s) { return strstr(s, "nan") || strstr(s, "NaN") || strstr(s, "inf") || strstr(s, ",,") || strstr(s, "[,") || strstr(s, ",]") || strstr(s, ":,") ; }

static void test_buf(void) {
    Buf b; buf_init(&b);
    buf_str(&b, "a\"b\\c\nd\t\x01"); buf_printf(&b, ","); buf_num(&b, NAN); buf_printf(&b, ","); buf_num(&b, 1.5);
    assert(strcmp(b.s, "\"a\\\"b\\\\c\\u000ad\\u0009\\u0001\",null,1.5000") == 0);
    for (int i = 0; i < 5000; i++) buf_printf(&b, "%d,", i);          /* growth */
    assert(b.len > 20000 && !b.oom);
    buf_free(&b);
    printf("  json: escaping, NaN->null, buffer growth\n");
}

static void test_snapshots_during_live_run(void) {
 Graph *g=make_grid(16,16); ScenarioConfig cfg=scenario_config_default(); Scenario *sc=scenario_generate(g,21,&cfg);
 Live *l=live_create(g,sc,STRAT_PRIORITY,8000,NULL); assert(l && live_start(l)==0);
 for(int i=0;i<120;i++){ l->last_wall=live_wall()-60.0/8000; live_tick(l); char *js=json_snapshot(l); assert(js && json_balanced(js) && !has_bad_number(js)); free(js); }
 l->last_wall=live_wall()-60;live_tick(l); assert(live_is_finished(l));
 char *js=json_snapshot(l);assert(strstr(js,"\"state\":\"finished\"") && strstr(js,"\"queue\":{\"cap\":8"));free(js);
 live_destroy(l);scenario_free(sc);graph_free(g);puts("  live snapshots: valid and completed");
}
static void test_comparison_json(void) {
    Graph *g = make_grid(12, 12); ScenarioConfig cfg = scenario_config_default();
    Scenario *sc = scenario_generate(g, 3, &cfg); Metrics a, b;
    assert(metrics_compare(g, sc, &a, &b) == 0);
    char *js = json_comparison(sc, &a, &b);
    assert(js && json_balanced(js) && !has_bad_number(js) && strstr(js, "\"fcfs\":{") && strstr(js, "\"priority\":{") && strstr(js, "\"ranking\":["));
    free(js);
    /* empty metrics (nothing happened) serialise as null, never as 0 or NaN */
    Scenario *e = mk_scenario(1, 1, 50); set_team(e, 0, TEAM_FIRE, 0); set_inc(e, 0, CAT_MEDICAL, 3, SEV_LOW, 1, 1, 3.0, 6);
    Graph *line = make_line(6); Metrics z, z2; assert(metrics_compare(line, e, &z, &z2) == 0);
    js = json_comparison(e, &z, &z2);
    assert(json_balanced(js) && strstr(js, "\"avg_wait\":null") && strstr(js, "\"avg_response\":null") && strstr(js, "\"completion_rate\":0.0000"));
    free(js);
    metrics_free(&a); metrics_free(&b); metrics_free(&z); metrics_free(&z2);
    scenario_free(sc); scenario_free(e); graph_free(g); graph_free(line);
    printf("  json: comparison output valid; empty metrics are null, not 0\n");
}
static void test_hello(void) {
    Graph *g = make_line(5); int sizes[2] = {5, 2};
    char *js = json_hello(g, 7, 2, sizes, 2);
    assert(json_balanced(js) && strstr(js, "\"nodes_kept\":5") && strstr(js, "\"nodes_dropped\":2") && strstr(js, "\"largest_sizes\":[5,2]") && strstr(js, "\"bounds\""));
    free(js); graph_free(g);
    printf("  json: hello/BFS summary\n");
}
int main(void) { test_buf(); test_hello(); test_comparison_json(); test_snapshots_during_live_run(); puts("test_json OK"); return 0; }
