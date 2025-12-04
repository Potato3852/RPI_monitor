#ifndef METRICS_H
#define METRIC_H

#include "monitor_types.h"

void metrics_init(void);

int metrics_collect_all(MetricData* buffer, int max_metrics);

float get_cpu_temperature(void);
float get_cpu_usage(void);
float get_memory_usage(void);
float get_disk_usage(const char* path);
unsigned long get_uptime(void);

#endif