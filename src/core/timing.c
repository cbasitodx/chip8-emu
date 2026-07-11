#include "core/timing.h"

const long timers_period_ns = NS_PER_SECOND / TIMERS_FREQ_HZ;
const long cpu_period_ns = NS_PER_SECOND / CPU_IPS;

bool timespec_due(struct timespec current, struct timespec target) {
    return target.tv_sec < current.tv_sec ||
        (
            target.tv_sec == current.tv_sec &&
            target.tv_nsec <= current.tv_nsec
        );
}

void timespec_add_ns(struct timespec *time, long ns) {
    time->tv_nsec += ns;
    while(time->tv_nsec >= NS_PER_SECOND) {
        time->tv_sec += 1;
        time->tv_nsec -= NS_PER_SECOND;
    }
}

struct timespec timespec_min(struct timespec a, struct timespec b) {
    if(a.tv_sec < b.tv_sec || (a.tv_sec == b.tv_sec && a.tv_nsec <= b.tv_nsec)) {
        return a;
    }

    return b;
}
