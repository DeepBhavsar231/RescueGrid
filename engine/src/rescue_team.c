/* rescue_team.c - single-threaded team state updates. */
#include "rescue_team.h"
#include <stdio.h>
#include <stdlib.h>

TeamTable *teams_create(const TeamSpec *specs, int n) {
    if (n < 0 || n > MAX_TEAMS) return NULL;
    TeamTable *tt = calloc(1, sizeof *tt);
    if (!tt) return NULL;
    tt->t = calloc((size_t)MAX_TEAMS, sizeof(RescueTeam));
    if (!tt->t) { free(tt); return NULL; }
    tt->n = n;
    static const char prefix[NUM_TEAM_TYPES] = {'A', 'F', 'P', 'D'};
    int per_type[NUM_TEAM_TYPES] = {0};
    for (int i = 0; i < n; i++) {
        RescueTeam *t = &tt->t[i];
        t->id = i + 1; t->type = specs[i].type; t->node = specs[i].node;
        t->status = TS_AVAILABLE; t->incident_id = 0;
        snprintf(t->label, sizeof t->label, "%c%d", prefix[t->type], ++per_type[t->type]);
    }
    return tt;
}
void teams_destroy(TeamTable *tt) {
    if (!tt) return;
    free(tt->t); free(tt);
}
int teams_available_of_type(TeamTable *tt, TeamType type) {
    int c = 0;
    for (int i = 0; i < tt->n; i++) if (tt->t[i].type == type && tt->t[i].status == TS_AVAILABLE) c++;
    return c;
}
void team_mark_on_the_way(TeamTable *tt, RescueTeam *t) { (void)tt;
    t->status = TS_ON_THE_WAY; }
void team_mark_at_scene(TeamTable *tt, RescueTeam *t) { (void)tt;
    t->status = TS_AT_SCENE; }
void team_release(TeamTable *tt, RescueTeam *t, int new_node) { (void)tt;
    t->status = TS_AVAILABLE; t->incident_id = 0; t->node = new_node; t->completed_jobs++;
    }
const char *team_type_name(TeamType t) {
    static const char *n[] = {"Ambulance", "Fire brigade", "Police unit", "Disaster rescue"};
    return n[t];
}
const char *team_status_name(TeamStatus s) {
    static const char *n[] = {"Available", "Assigned", "On the way", "At scene", "Off duty"};
    return n[s];
}
