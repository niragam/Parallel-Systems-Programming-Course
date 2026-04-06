#pragma once

#ifdef __cplusplus
extern "C" {
#endif

#include <pthread.h>
#include <stdint.h>

typedef struct thr_pool thr_pool_t;

extern thr_pool_t *thr_pool_create(uint32_t min_threads, uint32_t max_threads,
                                   uint32_t linger, pthread_attr_t *attr);

extern int thr_pool_queue(thr_pool_t *pool,
                          void *(*func)(void *), void *arg);

extern void thr_pool_wait(thr_pool_t *pool);

extern void thr_pool_destroy(thr_pool_t *pool);

#ifdef __cplusplus
}
#endif
