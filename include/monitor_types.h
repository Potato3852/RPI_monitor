#ifndef MONITOR_TYPES_H
#define MONITOR_TYPES_H

#include <stdint.h>
#include <time.h>

#pragma pack(push, 1)

typedef enum {
    METRIC_CPU_TEMP = 0,
    METRIC_CPU_USAGE,
    METRIC_MEMORY_USAGE,
    METRIC_DISK_USAGE,
    METRIC_UPTIME,
    METRIC_NETWORK_RX,
    METRIC_NETWORK_TX,
    METRIC_COUNT
} MetricType;

typedef enum {
    ALERT_NORMAL = 0,
    ALERT_WARNING,
    ALERT_CRITICAL,
    ALERT_UNKNOWN
} AlertLevel;

typedef struct {
    uint32_t timestamp;
    uint32_t type;
    float value;
    uint8_t alert;
} MetricData;

typedef struct {
    uint32_t magic;
    uint32_t version;
    uint32_t metric_count;
} PacketHeader;

#pragma pack(pop)

_Static_assert(sizeof(MetricData) == 17, "MetricData size mismatch!");
_Static_assert(sizeof(PacketHeader) == 12, "PacketHeader size mismatch!");

#endif