#include <immintrin.h>
#include <math.h>
#include <float.h>

#ifdef _MSC_VER
#define ALIGN32 __declspec(align(32))
#else
#define ALIGN32 __attribute__((aligned(32)))
#endif

/**
 * Scalar fallback for SIMD log — stores to aligned array, computes logf, reloads.
 * A true polynomial SIMD approximation (e.g. Cephes) would avoid the store/load penalty.
 */
static inline __m256 log_approx_ps(__m256 x) {
    ALIGN32 float temp[8];
    _mm256_store_ps(temp, x);
    for (int i = 0; i < 8; i++) {
        if (temp[i] <= 0.0f) return _mm256_set1_ps(NAN);
        temp[i] = logf(temp[i]);
    }
    return _mm256_load_ps(temp);
}

/**
 * Computes: sqrt(1 + (∑sqrt(Xk))^(1/3) / ∏(Xk^2 + 1))
 * Uses log-domain accumulation for the product to avoid overflow.
 */
float formula1(float *x, unsigned int length) {
    if (!x || length == 0) return 0.0f;

    __m256 sum_sqrt = _mm256_setzero_ps();
    __m256 log_prod = _mm256_setzero_ps();
    unsigned int i = 0;

    for (; i + 7 < length; i += 8) {
        __m256 values = _mm256_loadu_ps(&x[i]);

        __m256 invalid_check = _mm256_or_ps(
            _mm256_cmp_ps(values, _mm256_setzero_ps(), _CMP_LT_OS),
            _mm256_cmp_ps(values, _mm256_set1_ps(INFINITY), _CMP_EQ_OS)
        );
        if (_mm256_movemask_ps(invalid_check)) return NAN;

        sum_sqrt = _mm256_add_ps(sum_sqrt, _mm256_sqrt_ps(values));

        __m256 squares = _mm256_mul_ps(values, values);
        __m256 term = _mm256_add_ps(squares, _mm256_set1_ps(1.0f));

        log_prod = _mm256_add_ps(log_prod, log_approx_ps(term));
    }

    /* Horizontal sum reduction */
    __m128 sum = _mm_add_ps(
        _mm256_castps256_ps128(sum_sqrt),
        _mm256_extractf128_ps(sum_sqrt, 1)
    );
    sum = _mm_hadd_ps(sum, sum);
    sum = _mm_hadd_ps(sum, sum);
    float final_sum = _mm_cvtss_f32(sum);

    /* Horizontal log reduction */
    __m128 log_sum = _mm_add_ps(
        _mm256_castps256_ps128(log_prod),
        _mm256_extractf128_ps(log_prod, 1)
    );
    log_sum = _mm_hadd_ps(log_sum, log_sum);
    log_sum = _mm_hadd_ps(log_sum, log_sum);
    float log_result = _mm_cvtss_f32(log_sum);

    /* Scalar remainder */
    for (; i < length; i++) {
        if (x[i] < 0.0f || isinf(x[i])) return NAN;
        final_sum += sqrtf(x[i]);
        float term = x[i] * x[i] + 1.0f;
        if (term <= 0.0f || isinf(term)) return NAN;
        log_result += logf(term);
    }

    float product = expf(log_result);
    if (final_sum > FLT_MAX || product > FLT_MAX || product == 0.0f) return NAN;

    return sqrtf(1.0f + cbrtf(final_sum) / product);
}
