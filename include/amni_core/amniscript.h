#ifndef AMNI_SCRIPT_H
#define AMNI_SCRIPT_H
/* Run an AmniScript program. Printed output (text) is written to out
   (null-terminated, capped at outsz). Returns 0 on success, 1 on error
   (error message written to out). */
int amni_script_run(const char* src, int srclen, char* out, int outsz);
#endif
