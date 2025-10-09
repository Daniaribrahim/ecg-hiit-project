#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ecg_io.h"
#include "filters.h"

#define MAX_N 5000000

static void usage(void){
    fprintf(stderr,
        "preprocess_pt --in <input.csv> --out <filtered.csv> --fs <Hz>\n"
        "  [--mode pt|wide] [--notch] [--zero] [--hp <Hz>] [--lp <Hz>] [--f0 50] [--Q 30]\n"
    );
}

int main(int argc, char** argv){
    const char* in = NULL;
    const char* out = "filtered.csv";
    double fs = 250.0;
    preprocess_cfg_t cfg = { PREP_PT, 1, 250.0, 5.0, 15.0, 50.0, 30.0, 1 };

    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--in") && i+1<argc) in = argv[++i];
        else if(!strcmp(argv[i],"--out") && i+1<argc) out = argv[++i];
        else if(!strcmp(argv[i],"--fs") && i+1<argc) fs = atof(argv[++i]);
        else if(!strcmp(argv[i],"--mode") && i+1<argc){
            const char* m = argv[++i];
            cfg.mode = (!strcmp(m,"pt"))? PREP_PT : PREP_WIDE;
        }else if(!strcmp(argv[i],"--notch")) cfg.use_notch = 1;
        else if(!strcmp(argv[i],"--zero")) cfg.zero_phase = 1;
        else if(!strcmp(argv[i],"--hp") && i+1<argc) cfg.hp_fc = atof(argv[++i]);
        else if(!strcmp(argv[i],"--lp") && i+1<argc) cfg.lp_fc = atof(argv[++i]);
        else if(!strcmp(argv[i],"--f0") && i+1<argc) cfg.notch_f0 = atof(argv[++i]);
        else if(!strcmp(argv[i],"--Q") && i+1<argc)  cfg.notch_Q  = atof(argv[++i]);
        else { usage(); return 1; }
    }
    if(!in){ usage(); return 1; }

    static double x[MAX_N];
    size_t n = load_csv(in, x, MAX_N);
    if(n==0){ fprintf(stderr,"failed to read %s\n", in); return 1; }

    cfg.fs = fs;
    preprocess_signal(x, n, &cfg);

    FILE* f = fopen(out,"w");
    if(!f){ fprintf(stderr,"cannot write %s\n", out); return 1; }
    for(size_t i=0;i<n;i++) fprintf(f, "%.10f\n", x[i]);
    fclose(f);

    printf("Wrote %s (%zu samples)\n", out, n);
    return 0;
}
