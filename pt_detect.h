#pragma once
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

typedef struct {
    double fs;
    double mwi_ms;
    double refr_ms;
    double thr_rel;
    int use_pt_logic;
} pt_cfg_t;

void pt_build_envelope(const double* x, size_t n, const pt_cfg_t* cfg, double* env_out);
size_t pt_detect_peaks(const double* x, const double* env, size_t n, const pt_cfg_t* cfg,
                       size_t* peaks, size_t max_peaks);
double median_copy(double* tmp, const double* x, size_t n);
int write_r_peaks_csv(const char* path, const double* x, const size_t* peaks, size_t k, double fs);
int write_envelope_csv(const char* path, const double* env, size_t n);

#ifdef __cplusplus
}
#endif
