#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double b0, b1, b2, a1, a2;
    double z1, z2;
} biquad_t;

void biquad_reset(biquad_t* s);
void biquad_design_lowpass(biquad_t* s, double fs, double fc, double Q);
void biquad_design_highpass(biquad_t* s, double fs, double fc, double Q);
void biquad_design_notch(biquad_t* s, double fs, double f0, double Q);
void biquad_process(biquad_t* s, double* x, size_t n);
void biquad_filtfilt(biquad_t* s, double* x, size_t n);

typedef enum { PREP_PT=0, PREP_WIDE=1 } prep_mode_t;

typedef struct {
    prep_mode_t mode;
    int use_notch;
    double fs;
    double hp_fc;
    double lp_fc;
    double notch_f0;
    double notch_Q;
    int zero_phase;
} preprocess_cfg_t;

void preprocess_signal(double* x, size_t n, const preprocess_cfg_t* cfg);

#ifdef __cplusplus
}
#endif
