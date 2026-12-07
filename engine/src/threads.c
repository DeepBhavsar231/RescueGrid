/* Single-threaded, wall-clock-paced discrete event simulation. */
#define _POSIX_C_SOURCE 200809L
#include "threads.h"
#include "metrics.h"
#include <stdlib.h>
#include <stdio.h>
#ifdef _WIN32
#include <windows.h>
double live_wall(void) { LARGE_INTEGER c, f; QueryPerformanceFrequency(&f); QueryPerformanceCounter(&c); return (double)c.QuadPart / (double)f.QuadPart; }
#else
#include <time.h>
double live_wall(void) { struct timespec t; clock_gettime(CLOCK_MONOTONIC,&t); return t.tv_sec+t.tv_nsec/1e9; }
#endif
Live *live_create(const Graph *g,const Scenario *sc,Strategy st,double speed,const char *path) {
 Live *l=calloc(1,sizeof *l); if(!l)return NULL;
 l->g=g;l->sc=sc;l->strat=st;l->speed=speed<0.1?0.1:speed;
 if(path) snprintf(l->results_path,sizeof l->results_path,"%s",path);
 l->sim=sim_create(g,sc,st); if(!l->sim){free(l);return NULL;} return l;
}
int live_start(Live *l){if(l->started)return -1;l->started=1;l->last_wall=live_wall();return 0;}
void live_tick(Live *l){
 if(!l || !l->started || l->finished)return;
 double w=live_wall(); if(!l->paused)l->vnow+=(w-l->last_wall)*l->speed/60.0; l->last_wall=w;
 if(l->vnow>l->sc->horizon_min)l->vnow=l->sc->horizon_min;
 if(l->paused)return;
 sim_run(l->sim,l->vnow,0);
 if(l->vnow>=l->sc->horizon_min){
  l->finished=1;l->paused=1;
  if(l->results_path[0]){Metrics m;if(metrics_compute(l->sim,&m)==0){char label[32];snprintf(label,sizeof label,"%s-live",strategy_name(l->strat));metrics_append_csv(l->results_path,l->sc,label,&m);metrics_free(&m);}}
 }
}
double live_clock(Live *l){return l->vnow;}
void live_pause(Live *l){live_tick(l);l->paused=1;}
void live_resume(Live *l){l->last_wall=live_wall();if(!l->finished)l->paused=0;}
void live_set_speed(Live *l,double s){live_tick(l);l->speed=s<0.1?0.1:s;}
int live_is_paused(Live *l){return l->paused;}
int live_is_finished(Live *l){return l->finished;}
void live_destroy(Live *l){if(l){sim_destroy(l->sim);free(l);}}
