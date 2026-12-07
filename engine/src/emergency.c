#include "emergency.h"

int severity_score(Severity s) {
    switch (s) { case SEV_CRITICAL: return 100; case SEV_HIGH: return 75; case SEV_MEDIUM: return 50; default: return 25; }
}
double people_score(int people) {
    if (people < 0) people = 0;
    if (people > 50) people = 50;          /* cap: 50+ people = maximum */
    return people * 100.0 / 50.0;
}
double compute_priority(Severity s, int people, double time_sens) {
    return 0.5 * severity_score(s) + 0.3 * people_score(people) + 0.2 * time_sens;
}
TeamType team_type_for_category(Category c) {
    switch (c) {
        case CAT_MEDICAL: case CAT_ACCIDENT: return TEAM_AMBULANCE;
        case CAT_FIRE: return TEAM_FIRE;
        case CAT_POLICE: return TEAM_POLICE;
        default: return TEAM_DISASTER;
    }
}
const char *category_name(Category c) {
    static const char *n[] = {"Medical", "Accident", "Fire", "Police", "Disaster"};
    return n[c];
}
const char *severity_name(Severity s) {
    static const char *n[] = {"Low", "Medium", "High", "Critical"};
    return n[s];
}
const char *status_name(EmergencyStatus s) {
    static const char *n[] = {"Not arrived", "Waiting for a team", "Team assigned", "Team at scene", "Completed"};
    return n[s];
}
