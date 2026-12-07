/* simulation.h - discrete-event simulation core shared by compare mode and (Stage 3) live mode. */
#ifndef SIMULATION_H
#define SIMULATION_H
#include "scenario.h"
#include "allocator.h"
#include "minheap.h"
#include "maxheap.h"
#include "hashmap.h"
#include "linkedlist.h"
#include "circular_queue.h"

typedef enum { STRAT_FCFS, STRAT_PRIORITY } Strategy;
/* Numeric order = order of handling when timestamps tie: free teams first, then arrivals. */
typedef enum { EV_SERVICE_DONE = 0, EV_TEAM_ARRIVAL = 1, EV_INCIDENT_ARRIVAL = 2 } EventType;
typedef struct { double time; EventType type; int incident_id; } SimEvent;

typedef struct { int *nodes; int n; double dist_m, time_min, start_min; int team_id, candidates, visited;
                 int *visit_order; int visit_len; } Route;
typedef struct { double t; int arrived, completed, pending, active; } Sample;

typedef struct {
    const Graph *g; const Scenario *sc; Strategy strat;
    Emergency *inc; int n_inc; int next_arrival;
    TeamTable *teams; Allocator *alloc;
    HashMap *inc_map, *team_map;            /* id -> pointer lookups */
    MinHeap *events; SimEvent *ev; int ev_n, ev_cap;
    MaxHeap *pending;
    EventLog *log;
    CircularQueue *incoming; int max_occupancy;
    Route *routes;                          /* indexed by incident index */
    Sample *samples; int n_samples, cap_samples;
    int arrived, completed;
    double clock;
    int external_arrivals;          /* optional external arrival mode */
    int assign_seq, last_assign_idx; /* counts successful assignments; index of the latest (for the visualiser) */
} Simulation;

Simulation *sim_create(const Graph *g, const Scenario *sc, Strategy strat);
Simulation *sim_create_live(const Graph *g, const Scenario *sc, Strategy strat);
void sim_destroy(Simulation *s);
/* Register an arriving incident. */
void sim_register_arrival(Simulation *s, Emergency *e);
int sim_manage_team(Simulation *s, int id, int type, int node, int available);
void sim_dispatch(Simulation *s);   /* try pending incidents in strategy order */
/* Process every event at the next timestamp, then try to dispatch. Returns 0 when nothing is left to do
 * (no events, or next event is after the horizon and drain==0). */
int  sim_step(Simulation *s, double horizon_min, int drain);
void sim_run(Simulation *s, double horizon_min, int drain);   /* loop sim_step; clock ends at horizon */
const char *strategy_name(Strategy s);
#endif
