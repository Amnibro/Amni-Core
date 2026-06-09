#include <stdio.h>
#include "amni_core/pipeline_phase1.h"
int main(void) {
    printf("Amni-Core Phase1 AMD Bootstrap (host-sim modular)\n");
    return run_phase1_pipeline("build/phase1_display.ppm");
}
