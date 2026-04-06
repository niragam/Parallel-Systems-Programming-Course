#if !defined(_REENTRANT)
#define _REENTRANT
#endif

#include "thr_pool.h"
#include <stdlib.h>
#include <signal.h>
#include <errno.h>
#include <pthread.h>
#include <time.h>

typedef struct job job_t;
struct job {
    job_t *job_next;
    void *(*job_func)(void *);
    void *job_arg;
};

typedef struct active active_t;
struct active {
    active_t *active_next;
    pthread_t active_tid;
};

struct thr_pool {
    thr_pool_t *pool_forw;
    thr_pool_t *pool_back;
    pthread_mutex_t pool_mutex;
    pthread_cond_t pool_busycv;
    pthread_cond_t pool_workcv;
    pthread_cond_t pool_waitcv;
    active_t *pool_active;
    job_t *pool_head;
    job_t *pool_tail;
    pthread_attr_t pool_attr;
    int pool_flags;
    uint32_t pool_linger;
    int pool_minimum;
    int pool_maximum;
    int pool_nthreads;
    int pool_idle;
};

#define POOL_WAIT    0x01
#define POOL_DESTROY 0x02

static thr_pool_t *thr_pools = NULL;
static pthread_mutex_t thr_pool_lock = PTHREAD_MUTEX_INITIALIZER;
static sigset_t fillset;

static void *worker_thread(void *);

static int create_worker(thr_pool_t *pool) {
    pthread_t thread;
    sigset_t oset;
    int error;

    (void)pthread_sigmask(SIG_SETMASK, &fillset, &oset);
    error = pthread_create(&thread, &pool->pool_attr, worker_thread, pool);
    (void)pthread_sigmask(SIG_SETMASK, &oset, NULL);
    return error;
}

static void worker_cleanup(void *arg) {
    thr_pool_t *pool = (thr_pool_t *)arg;
    --pool->pool_nthreads;
    if (pool->pool_flags & POOL_DESTROY) {
        if (pool->pool_nthreads == 0)
            (void)pthread_cond_broadcast(&pool->pool_busycv);
    } else if (pool->pool_head != NULL &&
               pool->pool_nthreads < pool->pool_maximum &&
               create_worker(pool) == 0) {
        pool->pool_nthreads++;
    }
    (void)pthread_mutex_unlock(&pool->pool_mutex);
}

static void notify_waiters(thr_pool_t *pool) {
    if (pool->pool_head == NULL && pool->pool_active == NULL) {
        pool->pool_flags &= ~POOL_WAIT;
        (void)pthread_cond_broadcast(&pool->pool_waitcv);
    }
}

static void job_cleanup(void *arg) {
    thr_pool_t *pool = (thr_pool_t *)arg;
    pthread_t my_tid = pthread_self();
    active_t *activep;
    active_t **activepp;

    (void)pthread_mutex_lock(&pool->pool_mutex);
    for (activepp = &pool->pool_active;
         (activep = *activepp) != NULL;
         activepp = &activep->active_next) {
        if (activep->active_tid == my_tid) {
            *activepp = activep->active_next;
            break;
        }
    }
    if (pool->pool_flags & POOL_WAIT)
        notify_waiters(pool);
}

static void *worker_thread(void *arg) {
    thr_pool_t *pool = (thr_pool_t *)arg;
    int timedout;
    job_t *job;
    void *(*func)(void *);
    active_t active;
    struct timespec ts;

    (void)pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push(worker_cleanup, pool);
    active.active_tid = pthread_self();

    for (;;) {
        (void)pthread_sigmask(SIG_SETMASK, &fillset, NULL);
        (void)pthread_setcanceltype(PTHREAD_CANCEL_DEFERRED, NULL);
        (void)pthread_setcancelstate(PTHREAD_CANCEL_ENABLE, NULL);

        timedout = 0;
        pool->pool_idle++;
        if (pool->pool_flags & POOL_WAIT)
            notify_waiters(pool);

        while (pool->pool_head == NULL &&
               !(pool->pool_flags & POOL_DESTROY)) {
            if (pool->pool_nthreads <= pool->pool_minimum) {
                (void)pthread_cond_wait(&pool->pool_workcv, &pool->pool_mutex);
            } else {
                if (pool->pool_linger == 0) {
                    /* linger=0: no timeout — wait indefinitely if at minimum, else exit */
                    timedout = 1;
                    break;
                }
                (void)clock_gettime(CLOCK_REALTIME, &ts);
                ts.tv_sec += pool->pool_linger;
                if (pthread_cond_timedwait(&pool->pool_workcv,
                                           &pool->pool_mutex, &ts) == ETIMEDOUT) {
                    timedout = 1;
                    break;
                }
            }
        }

        pool->pool_idle--;
        if (pool->pool_flags & POOL_DESTROY)
            break;

        if ((job = pool->pool_head) != NULL) {
            timedout = 0;
            func = job->job_func;
            arg = job->job_arg;
            pool->pool_head = job->job_next;
            if (job == pool->pool_tail)
                pool->pool_tail = NULL;
            active.active_next = pool->pool_active;
            pool->pool_active = &active;
            (void)pthread_mutex_unlock(&pool->pool_mutex);
            pthread_cleanup_push(job_cleanup, pool);
            free(job);
            (void)func(arg);
            pthread_cleanup_pop(1);
        }

        if (timedout && pool->pool_nthreads > pool->pool_minimum)
            break;
    }

    pthread_cleanup_pop(1);
    return NULL;
}

static void clone_attributes(pthread_attr_t *new_attr, pthread_attr_t *old_attr) {
    struct sched_param param;
    void *addr;
    size_t size;
    int value;

    (void)pthread_attr_init(new_attr);

    if (old_attr != NULL) {
        (void)pthread_attr_getstack(old_attr, &addr, &size);
        (void)pthread_attr_setstack(new_attr, NULL, size);
        (void)pthread_attr_getscope(old_attr, &value);
        (void)pthread_attr_setscope(new_attr, value);
        (void)pthread_attr_getinheritsched(old_attr, &value);
        (void)pthread_attr_setinheritsched(new_attr, value);
        (void)pthread_attr_getschedpolicy(old_attr, &value);
        (void)pthread_attr_setschedpolicy(new_attr, value);
        (void)pthread_attr_getschedparam(old_attr, &param);
        (void)pthread_attr_setschedparam(new_attr, &param);
        (void)pthread_attr_getguardsize(old_attr, &size);
        (void)pthread_attr_setguardsize(new_attr, size);
    }

    (void)pthread_attr_setdetachstate(new_attr, PTHREAD_CREATE_DETACHED);
}

thr_pool_t *thr_pool_create(uint32_t min_threads, uint32_t max_threads,
                            uint32_t linger, pthread_attr_t *attr) {
    thr_pool_t *pool;

    (void)sigfillset(&fillset);

    if (min_threads > max_threads || max_threads < 1) {
        errno = EINVAL;
        return NULL;
    }

    if ((pool = malloc(sizeof(*pool))) == NULL) {
        errno = ENOMEM;
        return NULL;
    }

    (void)pthread_mutex_init(&pool->pool_mutex, NULL);
    (void)pthread_cond_init(&pool->pool_busycv, NULL);
    (void)pthread_cond_init(&pool->pool_workcv, NULL);
    (void)pthread_cond_init(&pool->pool_waitcv, NULL);
    pool->pool_active = NULL;
    pool->pool_head = NULL;
    pool->pool_tail = NULL;
    pool->pool_flags = 0;
    pool->pool_linger = linger;
    pool->pool_minimum = min_threads;
    pool->pool_maximum = max_threads;
    pool->pool_nthreads = 0;
    pool->pool_idle = 0;

    clone_attributes(&pool->pool_attr, attr);

    (void)pthread_mutex_lock(&thr_pool_lock);
    if (thr_pools == NULL) {
        pool->pool_forw = pool;
        pool->pool_back = pool;
        thr_pools = pool;
    } else {
        thr_pools->pool_back->pool_forw = pool;
        pool->pool_forw = thr_pools;
        pool->pool_back = thr_pools->pool_back;
        thr_pools->pool_back = pool;
    }
    (void)pthread_mutex_unlock(&thr_pool_lock);

    for (uint32_t i = 0; i < min_threads; i++) {
        if (create_worker(pool) == 0)
            pool->pool_nthreads++;
        else
            break;
    }

    return pool;
}

int thr_pool_queue(thr_pool_t *pool, void *(*func)(void *), void *arg) {
    job_t *job;

    if ((job = malloc(sizeof(*job))) == NULL) {
        errno = ENOMEM;
        return -1;
    }
    job->job_next = NULL;
    job->job_func = func;
    job->job_arg = arg;

    (void)pthread_mutex_lock(&pool->pool_mutex);

    if (pool->pool_head == NULL)
        pool->pool_head = job;
    else
        pool->pool_tail->job_next = job;
    pool->pool_tail = job;

    if (pool->pool_idle > 0) {
        pthread_cond_signal(&pool->pool_workcv);
    } else if (pool->pool_nthreads < pool->pool_maximum) {
        if (create_worker(pool) == 0)
            pool->pool_nthreads++;
    }

    (void)pthread_mutex_unlock(&pool->pool_mutex);
    return 0;
}

void thr_pool_wait(thr_pool_t *pool) {
    (void)pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push((void (*)(void *))pthread_mutex_unlock,
                         (void *)&pool->pool_mutex);
    while (pool->pool_head != NULL || pool->pool_active != NULL) {
        pool->pool_flags |= POOL_WAIT;
        (void)pthread_cond_wait(&pool->pool_waitcv, &pool->pool_mutex);
    }
    pthread_cleanup_pop(1);
}

void thr_pool_destroy(thr_pool_t *pool) {
    active_t *activep;
    job_t *job;

    (void)pthread_mutex_lock(&pool->pool_mutex);
    pthread_cleanup_push((void (*)(void *))pthread_mutex_unlock,
                         (void *)&pool->pool_mutex);

    pool->pool_flags |= POOL_DESTROY;
    (void)pthread_cond_broadcast(&pool->pool_workcv);

    for (activep = pool->pool_active; activep != NULL;
         activep = activep->active_next)
        (void)pthread_cancel(activep->active_tid);

    while (pool->pool_active != NULL) {
        pool->pool_flags |= POOL_WAIT;
        (void)pthread_cond_wait(&pool->pool_waitcv, &pool->pool_mutex);
    }

    while (pool->pool_nthreads != 0)
        (void)pthread_cond_wait(&pool->pool_busycv, &pool->pool_mutex);

    pthread_cleanup_pop(1);

    (void)pthread_mutex_lock(&thr_pool_lock);
    if (thr_pools == pool)
        thr_pools = pool->pool_forw;
    if (thr_pools == pool)
        thr_pools = NULL;
    else {
        pool->pool_back->pool_forw = pool->pool_forw;
        pool->pool_forw->pool_back = pool->pool_back;
    }
    (void)pthread_mutex_unlock(&thr_pool_lock);

    for (job = pool->pool_head; job != NULL; job = pool->pool_head) {
        pool->pool_head = job->job_next;
        free(job);
    }
    (void)pthread_attr_destroy(&pool->pool_attr);
    free(pool);
}
