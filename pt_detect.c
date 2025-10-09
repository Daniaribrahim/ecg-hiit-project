#include "pt_detect.h"
#include <stdlib.h>
#include <stdio.h>
#include <string.h>
#include <math.h>

static void derivative5(const double* x, size_t n, double* y){
    if(n<5){ for(size_t i=0;i<n;i++) y[i]=0.0; return; }
    y[0]=0.0; y[1]=0.0; y[n-2]=0.0; y[n-1]=0.0;
    for(size_t i=2;i<n-2;i++){
        y[i] = (-x[i-2] - 2.0*x[i-1] + 2.0*x[i+1] + x[i+2]) * 0.125;
    }
}

static void square_sig(const double* x, size_t n, double* y){
    for(size_t i=0;i<n;i++) y[i] = x[i]*x[i];
}

static void moving_avg(const double* x, size_t n, size_t win, double* y){
    if(win<1){ for(size_t i=0;i<n;i++) y[i]=x[i]; return; }
    double sum=0.0;
    size_t i=0;
    for(; i<win && i<n; ++i) sum += x[i];
    for(size_t k=0;k<n;k++){
        if(k==0){
            y[0] = sum/(double)win;
        }else{
            size_t add_i = k+win-1;
            size_t rem_i = k-1;
            if(add_i < n) sum += x[add_i];
            if(rem_i < n) sum -= x[rem_i];
            y[k] = sum / (double)win;
        }
    }
}

double median_copy(double* tmp, const double* x, size_t n){
    memcpy(tmp, x, n*sizeof(double));
    int cmp(const void* a, const void* b)
    {
        const double da = *(const double*)a, db = *(const double*)b;
        return (da<db)?-1:((da>db)?1:0);
    }
    qsort(tmp, n, sizeof(double), cmp);
    if(n==0) return 0.0;
    if(n%2) return tmp[n/2];
    return 0.5*(tmp[n/2-1]+tmp[n/2]);
}

void pt_build_envelope(const double* x, size_t n, const pt_cfg_t* cfg, double* env_out){
    double* d = (double*)malloc(n*sizeof(double));
    double* q = (double*)malloc(n*sizeof(double));
    if(!d || !q){ free(d); free(q); return; }
    derivative5(x, n, d);
    square_sig(d, n, q);
    size_t win = (size_t) llround((cfg->mwi_ms * 0.001) * cfg->fs);
    if(win<1) win = 1;
    moving_avg(q, n, win, env_out);
    free(d); free(q);
}

static int is_local_max(const double* s, size_t n, size_t i){
    if(i==0 || i+1>=n) return 0;
    return (s[i] >= s[i-1] && s[i] >= s[i+1]);
}

size_t pt_detect_peaks(const double* x, const double* env, size_t n, const pt_cfg_t* cfg,
                       size_t* peaks, size_t max_peaks){
    const size_t refr = (size_t) llround((cfg->refr_ms*0.001)*cfg->fs);
    size_t k=0;
    if(n==0) return 0;

    double* tmp = (double*)malloc(n*sizeof(double));
    double thr = 0.0;
    double signal_level = 0.0, noise_level = 0.0;

    if(!cfg->use_pt_logic){
        double med = median_copy(tmp, env, n);
        thr = cfg->thr_rel * med;
    }else{
        size_t n0 = (size_t) (cfg->fs * 1.0);
        if(n0>n) n0=n;
        double med0 = median_copy(tmp, env, n0);
        noise_level  = 0.5 * med0;
        signal_level = 2.0 * med0;
        thr = noise_level + 0.25*(signal_level - noise_level);
    }

    size_t last_peak = 0;
    int have_last = 0;

    for(size_t i=1;i+1<n;i++){
        if(!is_local_max(env, n, i)) continue;
        double v = env[i];
        int pass = 0;

        if(!cfg->use_pt_logic){
            pass = (v >= thr);
        }else{
            if(v >= thr){
                pass = 1;
                signal_level = 0.125*v + 0.875*signal_level;
            }else{
                noise_level = 0.125*v + 0.875*noise_level;
            }
            thr = noise_level + 0.25*(signal_level - noise_level);
        }

        if(!pass) continue;
        if(have_last && (i - last_peak) < refr) continue;

        size_t w = (size_t) llround((cfg->mwi_ms * 0.001) * cfg->fs);
        if(w<1) w=1;
        size_t a = (i>w/2)? i - w/2 : 0;
        size_t b = (i + w/2 + 1 < n)? i + w/2 + 1 : n;

        size_t r = a;
        double maxv = x[a];
        for(size_t j=a;j<b;j++){
            if(x[j] > maxv){ maxv = x[j]; r = j; }
        }

        if(k < max_peaks){
            peaks[k++] = r;
            last_peak = r;
            have_last = 1;
        }else break;
    }

    free(tmp);
    return k;
}

int write_r_peaks_csv(const char* path, const double* x, const size_t* peaks, size_t k, double fs){
    FILE* f = fopen(path, "w");
    if(!f){ fprintf(stderr, "cannot write %s\n", path); return 0; }
    fprintf(f, "sample_index,time_s,amplitude\n");
    for(size_t i=0;i<k;i++){
        double t = (double)peaks[i] / fs;
        fprintf(f, "%zu,%.6f,%.10f\n", peaks[i], t, x[peaks[i]]);
    }
    fclose(f);
    return 1;
}

int write_envelope_csv(const char* path, const double* env, size_t n){
    FILE* f = fopen(path, "w");
    if(!f){ fprintf(stderr, "cannot write %s\n", path); return 0; }
    for(size_t i=0;i<n;i++){
        fprintf(f, "%.10f\n", env[i]);
    }
    fclose(f);
    return 1;
}
