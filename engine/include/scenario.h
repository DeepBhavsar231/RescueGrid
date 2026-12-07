/* scenario.h - the immutable, pre-generated input shared by both strategies. */
#ifndef SCENARIO_H
#define SCENARIO_H
#include "graph.h"
#include "emergency.h"

typedef struct { int target_incidents; double horizon_min; int n_amb, n_fire, n_police, n_disaster; } ScenarioConfig;
typedef struct {
    unsigned long long seed; double horizon_min;
    int n_incidents; Emergency *incidents;   /* sorted by creation time, ids 1..n */
    int n_teams; TeamSpec *teams;
} Scenario;

ScenarioConfig scenario_config_default(void);          /* 40 incidents, 120 min, 4/3/2/1 teams */
Scenario *scenario_generate(const Graph *g, unsigned long long seed, const ScenarioConfig *cfg);
void scenario_free(Scenario *s);
#endif
