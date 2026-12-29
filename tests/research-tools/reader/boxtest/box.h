#include <emmintrin.h>
static const float *margin; static void *run_box;
static inline int edges(const __m128 *h, __m128 mid, __m128 err) {
    const __m128 sign = _mm_set1_ps(-0.0f), not_w = _mm_setr_ps(-0.0f, -0.0f, -0.0f, 0); __m128 a = _mm_setzero_ps(), b = a, w, p, q, most, least, less = _mm_xor_ps(err, sign);
    for (int i = 0; i < 3; i++) { w = _mm_shuffle_ps(h[i], h[i], 0xff); a += _mm_andnot_ps(sign, w + h[i]); b += _mm_andnot_ps(sign, w + _mm_xor_ps(h[i], not_w)); }
    w = _mm_shuffle_ps(mid, mid, 0xff); p = w + mid; q = w + _mm_xor_ps(mid, not_w); most = _mm_min_ps(p + a, q + b); least = _mm_min_ps(p - a, q - b);
    if (_mm_movemask_ps(_mm_cmplt_ps(most, less))) return 0;
    if (_mm_movemask_ps(_mm_cmpgt_ps(least, err)) == 15) return 2;
    return _mm_movemask_ps(_mm_cmpgt_ps(most, err)) == 15 && _mm_movemask_ps(_mm_cmplt_ps(least, less)) ? 1 : -1;
}
static int __cdecl box(const float *m, const float *lo, const float *hi) {
    const __m128 sign = _mm_set1_ps(-0.0f); __m128 h[3], mid = _mm_loadu_ps(m + 12) * 2, all = _mm_andnot_ps(sign, mid);
    for (int i = 0; i < 3; i++) { __m128 row = _mm_loadu_ps(m + 4 * i), t = row * _mm_set1_ps(lo[i] + lo[i]); h[i] = row * _mm_set1_ps(hi[i] - lo[i]); mid += t + h[i]; all += _mm_andnot_ps(sign, t) + _mm_andnot_ps(sign, h[i]); }
    __m128 err = (all + _mm_shuffle_ps(all, all, 0xff)) * _mm_set1_ps(2e-6f) + _mm_set1_ps(1e-30f), s = _mm_setr_ps(*margin, *margin, *margin, 1); int in = edges(h, mid, err); if (in != 1) return in;
    for (int i = 0; i < 3; i++) h[i] *= s; in = edges(h, mid * s, err); return in == 2 ? 5 : in < 0 ? in : 1;
}
