/* emergency.h - incident record, priority model P = 0.5*S + 0.3*A + 0.2*T (illustrative, not a triage standard). */
#ifndef EMERGENCY_H
#define EMERGENCY_H
#include "rescue_team.h"

#define NUM_CATEGORIES 5
#define NUM_SEVERITIES 4
typedef enum { CAT_MEDICAL, CAT_ACCIDENT, CAT_FIRE, CAT_POLICE, CAT_DISASTER } Category;
typedef enum { SEV_LOW, SEV_MEDIUM, SEV_HIGH, SEV_CRITICAL } Severity;
typedef enum { ST_NOT_ARRIVED, ST_PENDING, ST_ASSIGNED, ST_AT_SCENE, ST_COMPLETED } EmergencyStatus;

typedef struct {
    int id;
    Category cat;
    int node; double lat, lon;
    Severity sev;
    int people;
    double time_sens;       /* T, 0..100 */
    double priority;        /* P         */
    double created;         /* minutes   */
    double assigned, arrived, completed;   /* -1 until they happen */
    int team_id;            /* 0 until assigned */
    EmergencyStatus status;
    double service_min;     /* 5..20, fixed in the scenario so both strategies see it */
} Emergency;

int    severity_score(Severity s);                 /* 25/50/75/100 */
double people_score(int people);                   /* 0..100, capped at 50 people */
double compute_priority(Severity s, int people, double time_sens);
TeamType team_type_for_category(Category c);
const char *category_name(Category c);
const char *severity_name(Severity s);
const char *status_name(EmergencyStatus s);
#endif
