#include "amni_core/hadoop.h"
static void amhd_cp(char* d, const char* s, uint32_t m){ uint32_t i=0u; for(;i+1u<m&&s[i];++i) d[i]=s[i]; d[i]='\0'; }
void amni_hadoop_init(amni_hadoop_t* h){ h->n_files=0u; h->blocks_written=0u; h->rejected_repl_exceeded=0u; }
uint32_t amni_hadoop_create(amni_hadoop_t* h, const char* path){
  if(h->n_files>=AMNI_HADOOP_MAX_FILES) return 0u;
  amni_hadoop_file_t* f=&h->files[h->n_files++]; amhd_cp(f->path,path,128u); f->n_blocks=0u; return 1u;
}
uint32_t amni_hadoop_add_block(amni_hadoop_t* h, uint32_t fix, uint32_t repl){
  if(fix>=h->n_files) return 0u; amni_hadoop_file_t* f=&h->files[fix];
  if(repl>AMNI_HADOOP_DATANODES){ ++h->rejected_repl_exceeded; return 0u; }
  if(f->n_blocks>=AMNI_HADOOP_MAX_BLOCKS) return 0u;
  amni_hadoop_block_t* b=&f->blocks[f->n_blocks++]; b->repl=repl;
  for(uint32_t i=0u;i<repl;++i) b->nodes[i]=i%AMNI_HADOOP_DATANODES;
  ++h->blocks_written; return 1u;
}
