#ifndef AMNI_CORE_OLLAMA_H
#define AMNI_CORE_OLLAMA_H
#include <stdint.h>
#define AMNI_OLLAMA_MAX_MODELS 16u
typedef struct { char name[32]; uint32_t loaded; } amni_ollama_model_t;
typedef struct { amni_ollama_model_t models[AMNI_OLLAMA_MAX_MODELS]; uint32_t n_models; uint32_t generations; uint32_t rejected_model_not_loaded; } amni_ollama_t;
void amni_ollama_init(amni_ollama_t*);
uint32_t amni_ollama_pull(amni_ollama_t*, const char*);
uint32_t amni_ollama_load(amni_ollama_t*, uint32_t);
uint32_t amni_ollama_generate(amni_ollama_t*, uint32_t);
#endif
