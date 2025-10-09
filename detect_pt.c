#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "ecg_io.h"
#include "filters.h"
#include "pt_detect.h"

#define MAX_N 5000000
#define MAX_P 100000

static void usage(void){
    fprintf(stderr,
        "detect_pt --in <input.csv> --outdir <dir> --fs <Hz>\n"
        "  [--mode pt|wide] [--notch] [--zero]\n"
        "  [--mwi 150] [--refr 200] [--thr 0.35] [--pt]\n"
        "  [--no-pre]\n"
    );
}

static void join2(char* out, size_t L, const char* dir, const char* name){
    if(!dir||!*dir){ snprintf(out,L,"%s", name); return; }
    size_t ld = strlen(dir);
    if(dir[ld-1]=='/' || dir[ld-1]=='\\') snprintf(out,L,"%s%s",dir,name);
    else snprintf(out,L,"%s/%s",dir,name);
}

int main(int argc, char** argv){
    const char* in = NULL;
    const char* outdir = "out";
    double fs = 250.0;
    int do_pre = 1;

    preprocess_cfg_t pcfg = { PREP_PT, 1, 250.0, 5.0, 15.0, 50.0, 30.0, 1 };
    pt_cfg_t dcfg = { 250.0, 150.0, 200.0, 0.35, 0 };

    for(int i=1;i<argc;i++){
        if(!strcmp(argv[i],"--in") && i+1<argc) in = argv[++i];
        else if(!strcmp(argv[i],"--outdir") && i+1<argc) outdir = argv[++i];
        else if(!strcmp(argv[i],"--fs") && i+1<argc) fs = atof(argv[++i]);
        else if(!strcmp(argv[i],"--mode") && i+1<argc){
            const char* m = argv[++i];
            pcfg.mode = (!strcmp(m,"pt"))? PREP_PT : PREP_WIDE;
        }else if(!strcmp(argv[i],"--notch")) pcfg.use_notch = 1;
        else if(!strcmp(argv[i],"--zero")) pcfg.zero_phase = 1;
        else if(!strcmp(argv[i],"--mwi") && i+1<argc) dcfg.mwi_ms = atof(argv[++i]);
        else if(!strcmp(argv[i],"--refr") && i+1<argc) dcfg.refr_ms = atof(argv[++i]);
        else if(!strcmp(argv[i],"--thr") && i+1<argc)  dcfg.thr_rel  = atof(argv[++i]);
        else if(!strcmp(argv[i],"--pt")) dcfg.use_pt_logic = 1;
        else if(!strcmp(argv[i],"--no-pre")) do_pre = 0;
        else { usage(); return 1; }
    }
    if(!in){ usage(); return 1; }

    static double x[MAX_N], env[MAX_N];
    static size_t peaks[MAX_P];

    size_t n = load_csv(in, x, MAX_N);
    if(n==0){ fprintf(stderr,"failed to read %s\n", in); return 1; }

    pcfg.fs = dcfg.fs = fs;

    if(do_pre) preprocess_signal(x, n, &pcfg);

    pt_build_envelope(x, n, &dcfg, env);
    size_t k = pt_detect_peaks(x, env, n, &dcfg, peaks, MAX_P);

    char path_env[512], path_peaks[512];
    join2(path_env, sizeof(path_env), outdir, "envelope.csv");
    join2(path_peaks, sizeof(path_peaks), outdir, "r_peaks.csv");

    write_envelope_csv(path_env, env, n);
    write_r_peaks_csv(path_peaks, x, peaks, k, fs);

    printf("Detected %zu R-peaks (fs=%.1f Hz). Wrote:\n  %s\n  %s\n",
           k, fs, path_env, path_peaks);
    return 0;
}
