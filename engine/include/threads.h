/* Single-threaded live event loop; no POSIX worker requirements. */
#ifndef THREADS_H
#define THREADS_H
#include "simulation.h"
typedef struct Live {
 const Graph *g; const Scenario *sc; Strategy strat; Simulation *sim;
 char results_path[1024]; double vnow, speed, last_wall; int paused, finished, started, dijkstra_seq_sent;
} Live;
Live *live_create(const Graph *, const Scenario *, Strategy, double, const char *);
int live_start(Live *);
void live_pause(Live *); void live_resume(Live *); void live_set_speed(Live *, double);
double live_clock(Live *); int live_is_finished(Live *); int live_is_paused(Live *);
void live_destroy(Live *); double live_wall(void); void live_tick(Live *);
#endif
