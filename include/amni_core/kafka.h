#ifndef AMNI_CORE_KAFKA_H
#define AMNI_CORE_KAFKA_H
#include <stdint.h>
#define AMNI_KAFKA_TOPIC_MAX 4
#define AMNI_KAFKA_PART_PER_TOPIC 4
#define AMNI_KAFKA_NAME_MAX 24
typedef struct{
    uint64_t high_watermark;
    uint64_t log_start;
}amni_kafka_part_t;
typedef struct{
    uint32_t in_use;
    char name[AMNI_KAFKA_NAME_MAX];
    uint32_t partitions;
    amni_kafka_part_t parts[AMNI_KAFKA_PART_PER_TOPIC];
}amni_kafka_topic_t;
typedef struct{
    amni_kafka_topic_t topics[AMNI_KAFKA_TOPIC_MAX];
    uint64_t topic_creates;
    uint64_t produces;
    uint64_t fetches;
    uint64_t rejected_dup_topic;
    uint64_t rejected_no_topic;
    uint64_t rejected_bad_partition;
    uint64_t rejected_offset_past;
    uint64_t rejected_full;
}amni_kafka_ctx_t;
void amni_kafka_init(amni_kafka_ctx_t* ctx);
int amni_kafka_create_topic(amni_kafka_ctx_t* ctx, const char* name, uint32_t partitions);
uint64_t amni_kafka_produce(amni_kafka_ctx_t* ctx, const char* topic, uint32_t partition);
int amni_kafka_fetch(amni_kafka_ctx_t* ctx, const char* topic, uint32_t partition, uint64_t offset);
#endif
