#ifndef TIMING_H
#define TIMING_H

#include <time.h>
#include <stdbool.h>

#define TIMERS_FREQ_HZ 60
#define CPU_IPS 700
#define NS_PER_SECOND 1000000000L

extern long timers_period_ns;
extern long cpu_period_ns;

bool timespec_due(struct timespec current, struct timespec target);

void timespec_add_ns(struct timespec *time, long ns);

struct timespec timespec_min(struct timespec a, struct timespec b);

#endif
