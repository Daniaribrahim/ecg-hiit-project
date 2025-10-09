#include "filters.h"
#include <math.h>
#include <string.h>
#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

static void biquad_normalize(biquad_t* s, double a0, double a1, double a2, double b0, double b1, double b2){
    s->b0 = b0/a0; s->b1 = b1/a0; s->b2 = b2/a0;
    s->a1 = a1/a0; s->a2 = a2/a0;
}

void biquad_reset(biquad_t* s){ s->z1 = 0.0; s->z2 = 0.0; }

void biquad_design_lowpass(biquad_t* s, double fs, double fc, double Q){
    double w0 = 2.0*M_PI*fc/fs;
    double cosw0 = cos(w0), sinw0 = sin(w0);
    double alpha = sinw0/(2.0*Q);
    double b0 = (1.0 - cosw0)/2.0;
    double b1 = 1.0 - cosw0;
    double b2 = (1.0 - cosw0)/2.0;
    double a0 = 1.0 + alpha;
    double a1 = -2.0*cosw0;
    double a2 = 1.0 - alpha;
    biquad_normalize(s, a0, a1, a2, b0, b1, b2);
    biquad_reset(s);
}

void biquad_design_highpass(biquad_t* s, double fs, double fc, double Q){
    double w0 = 2.0*M_PI*fc/fs;
    double cosw0 = cos(w0), sinw0 = sin(w0);
    double alpha = sinw0/(2.0*Q);
    double b0 =  (1.0 + cosw0)/2.0;
    double b1 = -(1.0 + cosw0);
    double b2 =  (1.0 + cosw0)/2.0;
    double a0 = 1.0 + alpha;
    double a1 = -2.0*cosw0;
    double a2 = 1.0 - alpha;
    biquad_normalize(s, a0, a1, a2, b0, b1, b2);
    biquad_reset(s);
}

void biquad_design_notch(biquad_t* s, double fs, double f0, double Q){
    double w0 = 2.0*M_PI*f0/fs;
    double cosw0 = cos(w0), sinw0 = sin(w0);
    double alpha = sinw0/(2.0*Q);
    double b0 = 1.0;
    double b1 = -2.0*cosw0;
    double b2 = 1.0;
    double a0 = 1.0 + alpha;
    double a1 = -2.0*cosw0;
    double a2 = 1.0 - alpha;
    biquad_normalize(s, a0, a1, a2, b0, b1, b2);
    biquad_reset(s);
}

void biquad_process(biquad_t* s, double* x, size_t n){
    double b0=s->b0, b1=s->b1, b2=s->b2, a1=s->a1, a2=s->a2;
    double z1=s->z1, z2=s->z2;
    for(size_t i=0;i<n;i++){
        double in = x[i];
        double out = b0*in + z1;
        z1 = b1*in - a1*out + z2;
        z2 = b2*in - a2*out;
        x[i] = out;
    }
    s->z1 = z1; s->z2 = z2;
}

void biquad_filtfilt(biquad_t* s, double* x, size_t n){
    biquad_reset(s);
    biquad_process(s, x, n);
    for(size_t i=0;i<n/2;i++){ double t=x[i]; x[i]=x[n-1-i]; x[n-1-i]=t; }
    biquad_reset(s);
    biquad_process(s, x, n);
    for(size_t i=0;i<n/2;i++){ double t=x[i]; x[i]=x[n-1-i]; x[n-1-i]=t; }
}

void preprocess_signal(double* x, size_t n, const preprocess_cfg_t* cfg){
    if(!x || !cfg || n==0) return;
    const double fs = cfg->fs;
    const double Qbw = 0.7071067811865476;
    biquad_t hp, lp, nt;

    if(cfg->mode == PREP_PT){
        biquad_design_highpass(&hp, fs, cfg->hp_fc>0?cfg->hp_fc:5.0, Qbw);
        biquad_design_lowpass (&lp, fs, cfg->lp_fc>0?cfg->lp_fc:15.0, Qbw);
    }else{
        biquad_design_highpass(&hp, fs, cfg->hp_fc>0?cfg->hp_fc:0.5, Qbw);
        biquad_design_lowpass (&lp, fs, cfg->lp_fc>0?cfg->lp_fc:40.0, Qbw);
    }

    if(cfg->zero_phase) biquad_filtfilt(&hp, x, n); else biquad_process(&hp, x, n);
    if(cfg->zero_phase) biquad_filtfilt(&lp, x, n); else biquad_process(&lp, x, n);

    if(cfg->use_notch){
        biquad_design_notch(&nt, fs, cfg->notch_f0>0?cfg->notch_f0:50.0, cfg->notch_Q>0?cfg->notch_Q:30.0);
        if(cfg->zero_phase) biquad_filtfilt(&nt, x, n); else biquad_process(&nt, x, n);
    }
}
