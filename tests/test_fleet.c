#include "simulation.h"
#include "metrics.h"
#include <assert.h>
#include <stdio.h>
int main(void) {
    Graph *g=graph_create(2); graph_add_node(g,1,12,77); graph_add_node(g,2,12.01,77); graph_add_edge(g,0,1,100,10);
    ScenarioConfig cfg=scenario_config_default(); Scenario *sc=scenario_generate(g,42,&cfg);
    Simulation *s=sim_create(g,sc,STRAT_PRIORITY); assert(s && s->teams->n==10);
    assert(sim_manage_team(s,0,TEAM_FIRE,1,0)==11);
    void *ptr=NULL; assert(hashmap_get(s->team_map,11,&ptr)==1 && ptr==&s->teams->t[10]);
    assert(s->teams->t[10].status==TS_OFF_DUTY);
    assert(sim_manage_team(s,11,TEAM_POLICE,0,1)==11);
    assert(s->teams->t[10].type==TEAM_POLICE && s->teams->t[10].node==0);
    assert(sim_manage_team(s,11,0,999,1)==-1);
    s->teams->t[10].status=TS_ON_THE_WAY; s->teams->t[10].incident_id=99;
    assert(sim_manage_team(s,11,0,1,0)==-3);
    s->teams->t[10].status=TS_AVAILABLE; s->teams->t[10].incident_id=0;
    while(s->teams->n<MAX_TEAMS) assert(sim_manage_team(s,0,0,0,0)>0);
    assert(sim_manage_team(s,0,0,0,1)==-2);
    assert(hashmap_get(s->team_map,11,&ptr)==1 && ptr==&s->teams->t[10]);
    sim_run(s,120,0); Metrics m; assert(metrics_compute(s,&m)==0 && m.n_teams==32); metrics_free(&m);
    sim_destroy(s); scenario_free(sc); graph_free(g); puts("test_fleet OK"); return 0;
}
