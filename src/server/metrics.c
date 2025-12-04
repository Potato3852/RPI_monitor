#include "metrics.h"
#include "logger.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/statvfs.h>
#include <sys/sysinfo.h>

static unsigned long long last_total = 0;
static unsigned long long last_idle = 0;

void metrics_init(void) {
    LOG_INFO("Metrics system initialized");
}

// CPU_TEMPERATURE
float get_cpu_temperature(void) {
    FILE* fp = fopen("/sys/class/thermal/thermal_zone0/temp", "r");
    if(!fp) {
        LOG_ERROR("Cannot read CPU temperature");
        return -1.0f;
    }

    int temp_millic;
    if(scanf(fp, "%d", &temp_millic) != 1) {
        fclose(fp);
        LOG_ERROR("Invalid temperature format");
        return -1.0f;
    }

    fclose(fp);
    return temp_millic / 1000.0f;
}

// CPU_USAGE
float get_cpu_usage(void) {
    FILE* fp = fopen("/proc/stat", "r");
    if(!fp) {
        LOG_ERROR("Cannot read /proc/stat");
        return -1.0f;
    }

    unsigned long long user, nice, system, idle, iowait, irq, softirq;

    if(fscanf(fp, "cpu %llu %llu %llu %llu %llu %llu %llu", &user, &nice, &system, &idle, &iowait, &irq, &softirq) != 7) {
        fclose(fp);
        LOG_ERROR("Invalid /proc/stat format");
        return -1.0f;
    }

    fclose(fp);

    unsigned long long total = user + nice + system + idle + iowait + irq + softirq;
    unsigned long long idle_time = idle + iowait;

    float usage = 0.0f;

    if(last_total > 0 && last_idle > 0) {
        unsigned long long total_diff = total - last_total;
        unsigned long long idle_diff = idle_time - last_idle;

        if(total_diff > 0) {
            usage = 100.0f * (1.0f - (float)idle_diff / total_diff);
        }
    }

    last_total = total;
    last_idle = idle_time;

    return usage;
}

// MEMORY_USAGE
float get_memory_usage(void) {
    FILE* fp = fopen("/proc/meminfo", "r");
    if(!fp) {
        LOG_ERROR("Cannot read /proc/meminfo");
        return -1.0f;
    }

    char line[256];
    unsigned long total_mem = 0, free_mem = 0, buffers = 0, cached = 0;

    while(fgets(line, sizeof(line), fp)) {
        if(strstr(line, "MemTotal:")) {
            sscanf(line, "MemTotal: %lu kB", &total_mem);
        } else if(strstr(line, "MemFree:")) {
            sscanf(line, "MemFree: %lu kB", &free_mem);
        } else if(strstr(line, "Buffers:")) {
            sscanf(line, "Buffers: %lu kB", &buffers);
        } else if(strstr(line, "Cached:")) {
            sscanf(line, "Cached: %lu kB", &cached);
        }
    }

    fclose(fp);

    if(total_mem == 0) {
        LOG_ERROR("Cannot parse memory info");
        return -1.0f;
    }

    unsigned long used_mem = total_mem - (free_mem + buffers + cached);
    return 100.0f * used_mem / total_mem;
}

// DISK_USAGE
float get_disk_usage(const char* path) {
    struct statvfs fs;
    
    if(statvfs(path, &fs) != 0) {
        LOG_ERROR("Cannot get disk info for %s", path);
        return -1.0f;
    }

    unsigned long long total = fs.f_blocks * fs.f_frsize;
    unsigned long long free = fs.f_bfree * fs.f_frsize;
    unsigned long long used = total - free;
    
    return 100.0f * used / total;
}

// UPTIME
unsigned long get_uptime(void) {
    struct sysinfo info;

    if(sysinfo(&info) != 0) {
        LOG_ERROR("Cannot get system uptime");
        return 0;
    }
    
    return info.uptime;
}

// COLLECT_ALL_METRICS
int metrics_collect_all(MetricData* buffer, int max_metrics) {
    if(!buffer || max_metrics < METRIC_COUNT) {
        LOG_ERROR("Invalid buffer for metrics");
        return 0;
    }
    
    time_t now = time(NULL);
    int count = 0;

    // Temperature
    if(count < max_metrics) {
        buffer[count].timestamp = now;
        buffer[count].type = METRIC_CPU_TEMP;
        buffer[count].value = get_cpu_temperature();
        buffer[count].alert = (buffer[count].value > 80.0f) ? ALERT_CRITICAL : (buffer[count].value > 70.0f) ? ALERT_WARNING : ALERT_NORMAL;
        count++;
    }

    // CPU Usage
    if(count < max_metrics) {
        buffer[count].timestamp = now;
        buffer[count].type = METRIC_CPU_USAGE;
        buffer[count].value = get_cpu_usage();
        buffer[count].alert = (buffer[count].value > 90.0f) ? ALERT_CRITICAL : (buffer[count].value > 70.0f) ? ALERT_WARNING : ALERT_NORMAL;
        count++;
    }

    // Memory Usage
    if(count < max_metrics) {
        buffer[count].timestamp = now;
        buffer[count].type = METRIC_MEMORY_USAGE;
        buffer[count].value = get_memory_usage();
        buffer[count].alert = (buffer[count].value > 90.0f) ? ALERT_CRITICAL : (buffer[count].value > 70.0f) ? ALERT_WARNING : ALERT_NORMAL;
        count++;
    }

    // Disk Usage
    if(count < max_metrics) {
        buffer[count].timestamp = now;
        buffer[count].type = METRIC_DISK_USAGE;
        buffer[count].value = get_disk_usage("/");
        buffer[count].alert = (buffer[count].value > 90.0f) ? ALERT_CRITICAL : (buffer[count].value > 80.0f) ? ALERT_WARNING : ALERT_NORMAL;
        count++;
    }

    // Uptime
    if(count < max_metrics) {
        buffer[count].timestamp = now;
        buffer[count].type = METRIC_UPTIME;
        buffer[count].value = (float)get_uptime();
        buffer[count].alert = ALERT_NORMAL;
        count++;
    }

    LOG_DEBUG("Collected %d metrics", count);
    return count;
}