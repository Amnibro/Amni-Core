#ifndef AMNI_CORE_HADOOP_H
#define AMNI_CORE_HADOOP_H
#include <stdint.h>
#define AMNI_HADOOP_MAX_FILES 16u
#define AMNI_HADOOP_MAX_BLOCKS 32u
#define AMNI_HADOOP_DATANODES 8u
typedef struct { uint32_t repl; uint32_t nodes[AMNI_HADOOP_DATANODES]; } amni_hadoop_block_t;
typedef struct { char path[128]; amni_hadoop_block_t blocks[AMNI_HADOOP_MAX_BLOCKS]; uint32_t n_blocks; } amni_hadoop_file_t;
typedef struct { amni_hadoop_file_t files[AMNI_HADOOP_MAX_FILES]; uint32_t n_files; uint32_t blocks_written; uint32_t rejected_repl_exceeded; } amni_hadoop_t;
void amni_hadoop_init(amni_hadoop_t*);
uint32_t amni_hadoop_create(amni_hadoop_t*, const char*);
uint32_t amni_hadoop_add_block(amni_hadoop_t*, uint32_t, uint32_t);
#endif
