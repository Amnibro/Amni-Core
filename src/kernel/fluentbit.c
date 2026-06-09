#include "amni_core/fluentbit.h"
void amni_fb_init(amni_fb_t* f){ f->n_parsers=0u; f->parsed=0u; f->rejected_parser_mismatch=0u; }
uint32_t amni_fb_register_parser(amni_fb_t* f, uint32_t tag, uint32_t parser_id){
  if(f->n_parsers>=AMNI_FB_MAX_PARSERS) return 0u;
  amni_fb_parser_t* p=&f->parsers[f->n_parsers++]; p->tag=tag; p->parser_id=parser_id; return 1u;
}
uint32_t amni_fb_parse(amni_fb_t* f, uint32_t tag, uint32_t parser_id){
  for(uint32_t i=0u;i<f->n_parsers;++i) if(f->parsers[i].tag==tag){
    if(f->parsers[i].parser_id!=parser_id){ ++f->rejected_parser_mismatch; return 0u; }
    ++f->parsed; return 1u;
  }
  ++f->rejected_parser_mismatch; return 0u;
}
