/* rescue_team.h - rescue teams and the single-threaded team table. */
#ifndef RESCUE_TEAM_H
#define RESCUE_TEAM_H

#define NUM_TEAM_TYPES 4
#define MAX_TEAMS 32
typedef enum { TEAM_AMBULANCE, TEAM_FIRE, TEAM_POLICE, TEAM_DISASTER } TeamType;
typedef enum { TS_AVAILABLE, TS_ASSIGNED, TS_ON_THE_WAY, TS_AT_SCENE, TS_OFF_DUTY } TeamStatus;

typedef struct { int node; TeamType type; } TeamSpec;       /* immutable starting condition */

typedef struct {
    int id;                 /* 1..n                       */
    char label[16];          /* A1, F2, P1, D1             */
    TeamType type;
    int node;               /* current road node          */
    TeamStatus status;
    int incident_id;        /* 0 when free               */
    int completed_jobs;
    double joined_min;
} RescueTeam;

typedef struct {
    RescueTeam *t; int n;
} TeamTable;

TeamTable *teams_create(const TeamSpec *specs, int n);
void teams_destroy(TeamTable *tt);
int  teams_available_of_type(TeamTable *tt, TeamType type);          
void team_mark_on_the_way(TeamTable *tt, RescueTeam *t);
void team_mark_at_scene(TeamTable *tt, RescueTeam *t);
void team_release(TeamTable *tt, RescueTeam *t, int new_node);        /* back to Available at new_node */
const char *team_type_name(TeamType t);
const char *team_status_name(TeamStatus s);
#endif
