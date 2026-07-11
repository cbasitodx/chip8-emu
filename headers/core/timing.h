#ifndef TIMING_H
#define TIMING_H

#include <stdbool.h>
#include <time.h>

#define TIMERS_FREQ_HZ 60
#define CPU_IPS 700
#define NS_PER_SECOND 1000000000L

extern const long timers_period_ns;
extern const long cpu_period_ns;

bool timespec_due(struct timespec current, struct timespec target);
void timespec_add_ns(struct timespec *time, long ns);
struct timespec timespec_min(struct timespec a, struct timespec b);

#endif
