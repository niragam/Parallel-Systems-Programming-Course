#include <immintrin.h>
#include <stdint.h>
#include <string.h>
#define MAX_STR 256

static inline __m128i process_chunk_16(__m128i chars) {
    /* A-Z (0-25) */
    __m128i upper_mask = _mm_and_si128(
        _mm_cmpgt_epi8(chars, _mm_set1_epi8('A' - 1)),
        _mm_cmplt_epi8(chars, _mm_set1_epi8('Z' + 1))
    );
    __m128i upper_vals = _mm_and_si128(
        _mm_sub_epi8(chars, _mm_set1_epi8('A')),
        upper_mask
    );

    /* a-z (26-51) */
    __m128i lower_mask = _mm_and_si128(
        _mm_cmpgt_epi8(chars, _mm_set1_epi8('a' - 1)),
        _mm_cmplt_epi8(chars, _mm_set1_epi8('z' + 1))
    );
    __m128i lower_vals = _mm_and_si128(
        _mm_add_epi8(
            _mm_sub_epi8(chars, _mm_set1_epi8('a')),
            _mm_set1_epi8(26)
        ),
        lower_mask
    );

    /* 0-9 (52-61) */
    __m128i digit_mask = _mm_and_si128(
        _mm_cmpgt_epi8(chars, _mm_set1_epi8('0' - 1)),
        _mm_cmplt_epi8(chars, _mm_set1_epi8('9' + 1))
    );
    __m128i digit_vals = _mm_and_si128(
        _mm_add_epi8(
            _mm_sub_epi8(chars, _mm_set1_epi8('0')),
            _mm_set1_epi8(52)
        ),
        digit_mask
    );

    /* Special chars (+ = 62, / = 63) */
    __m128i plus_mask = _mm_cmpeq_epi8(chars, _mm_set1_epi8('+'));
    __m128i slash_mask = _mm_cmpeq_epi8(chars, _mm_set1_epi8('/'));
    __m128i special_vals = _mm_or_si128(
        _mm_and_si128(plus_mask, _mm_set1_epi8(62)),
        _mm_and_si128(slash_mask, _mm_set1_epi8(63))
    );

    /* Combine valid masks */
    __m128i valid_mask = _mm_or_si128(
        _mm_or_si128(upper_mask, lower_mask),
        _mm_or_si128(digit_mask, _mm_or_si128(plus_mask, slash_mask))
    );

    /* Combine all values; mark invalid as 0x80 (-128) */
    return _mm_or_si128(
        _mm_and_si128(
            _mm_or_si128(
                _mm_or_si128(upper_vals, lower_vals),
                _mm_or_si128(digit_vals, special_vals)
            ),
            valid_mask
        ),
        _mm_andnot_si128(valid_mask, _mm_set1_epi8((char)0x80))
    );
}

static inline uint64_t accumulate_b64(const char *str, int len) {
    uint64_t result = 0;
    int i;

    /* Process 16 bytes at a time */
    for (i = 0; i + 16 <= len; i += 16) {
        __m128i chunk = _mm_loadu_si128((__m128i *)(str + i));
        __m128i processed = process_chunk_16(chunk);

        unsigned char values[16];
        _mm_storeu_si128((__m128i *)values, processed);

        for (int j = 0; j < 16; j++) {
            if ((signed char)values[j] >= 0) {
                result = result * 64 + values[j];
            }
        }
    }

    /* Handle remaining bytes with SIMD */
    if (i < len) {
        __m128i chunk = _mm_loadu_si128((__m128i *)(str + i));
        __m128i processed = process_chunk_16(chunk);

        int remaining = len - i;
        __m128i mask = _mm_cmpgt_epi8(
            _mm_set1_epi8((char)remaining),
            _mm_setr_epi8(0, 1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15)
        );
        processed = _mm_and_si128(processed, mask);

        unsigned char values[16];
        _mm_storeu_si128((__m128i *)values, processed);

        for (int j = 0; j < remaining; j++) {
            if ((signed char)values[j] >= 0) {
                result = result * 64 + values[j];
            }
        }
    }

    return result;
}

int b64_distance(char str1[MAX_STR], char str2[MAX_STR]) {
    uint64_t val1 = accumulate_b64(str1, strlen(str1));
    uint64_t val2 = accumulate_b64(str2, strlen(str2));
    return (int)(val2 - val1);
}
