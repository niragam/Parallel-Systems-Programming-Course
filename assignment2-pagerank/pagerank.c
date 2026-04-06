#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include "graph.h"
#include "thr_pool.h"
#include "pagerank.h"

#define D 0.15

typedef enum {
    OP_INIT_RANKS,
    OP_OUTLINKS,
    OP_INBOUND_COUNT,
    OP_ALLOC_REVERSE,
    OP_FILL_REVERSE,
    OP_SUM_NO_OUTLINKS_INIT,
    OP_SUM_NO_OUTLINKS_CHUNK,
    OP_COMPUTE_RANK,
    OP_COPY_RANKS,
} OperationType;

typedef struct {
    Graph *g;
    int N;

    float *ranks;
    float *newRanks;
    int *outlinks;
    int *reverseAdjSize;
    int **reverseAdj;
    int *reverseAdjIndex;

    int tasks_for_summing;
    int no_outlink_chunk_size;
    float *partial_sums;
    float sumB;
} PageRankData;

typedef struct {
    int start;
    int end;
    OperationType op;
    PageRankData *data;
} parallel_for_args_t;

static void *parallel_for_worker(void *arg) {
    parallel_for_args_t *pf = (parallel_for_args_t *)arg;
    int start = pf->start;
    int end = pf->end;
    OperationType op = pf->op;
    PageRankData *d = pf->data;
    free(pf);

    switch (op) {
        case OP_INIT_RANKS:
            for (int i = start; i < end; i++)
                d->ranks[i] = 1.0f / d->N;
            break;

        case OP_OUTLINKS:
            for (int i = start; i < end; i++) {
                node *v = d->g->adjacencyLists[i];
                int count = 0;
                while (v) { count++; v = v->next; }
                d->outlinks[i] = count;
            }
            break;

        case OP_INBOUND_COUNT:
            for (int i = start; i < end; i++) {
                node *v = d->g->adjacencyLists[i];
                while (v) {
                    __sync_fetch_and_add(&d->reverseAdjSize[v->v], 1);
                    v = v->next;
                }
            }
            break;

        case OP_ALLOC_REVERSE:
            for (int i = start; i < end; i++)
                d->reverseAdj[i] = (int *)malloc(d->reverseAdjSize[i] * sizeof(int));
            break;

        case OP_FILL_REVERSE:
            for (int i = start; i < end; i++) {
                node *v = d->g->adjacencyLists[i];
                while (v) {
                    int dest = v->v;
                    int idx = __sync_fetch_and_add(&d->reverseAdjIndex[dest], 1);
                    d->reverseAdj[dest][idx] = i;
                    v = v->next;
                }
            }
            break;

        case OP_SUM_NO_OUTLINKS_INIT:
            for (int i = start; i < end; i++)
                d->partial_sums[i] = 0.0f;
            break;

        case OP_SUM_NO_OUTLINKS_CHUNK: {
            int chunk_id = start / d->no_outlink_chunk_size;
            float local_sum = 0.0f;
            for (int i = start; i < end; i++) {
                if (d->outlinks[i] == 0)
                    local_sum += d->ranks[i];
            }
            d->partial_sums[chunk_id] = local_sum;
        } break;

        case OP_COMPUTE_RANK:
            for (int i = start; i < end; i++) {
                double sumA = 0.0;
                int inCount = d->reverseAdjSize[i];
                for (int idx = 0; idx < inCount; idx++) {
                    int u = d->reverseAdj[i][idx];
                    sumA += d->ranks[u] / d->outlinks[u];
                }
                d->newRanks[i] = (D / d->N) + (1 - D) * (sumA + d->sumB);
            }
            break;

        case OP_COPY_RANKS:
            for (int i = start; i < end; i++)
                d->ranks[i] = d->newRanks[i];
            break;
    }

    return NULL;
}

static void parallel_for(thr_pool_t *pool, PageRankData *d, OperationType op, int n, int chunk_size) {
    if (n <= 0) return;
    if (chunk_size <= 0) chunk_size = 1;

    int start = 0;
    while (start < n) {
        int end = start + chunk_size;
        if (end > n) end = n;

        parallel_for_args_t *pf = (parallel_for_args_t *)malloc(sizeof(parallel_for_args_t));
        pf->start = start;
        pf->end = end;
        pf->op = op;
        pf->data = d;

        thr_pool_queue(pool, parallel_for_worker, pf);
        start = end;
    }
    thr_pool_wait(pool);
}

void PageRank(Graph *g, int iterations, float *ranks) {
    PageRankData d = {0};
    unsigned int node_count = g->numVertices;
    d.g = g;
    d.N = (int)node_count;
    d.ranks = ranks;
    d.newRanks = (float *)malloc(node_count * sizeof(float));
    d.outlinks = (int *)calloc(node_count, sizeof(int));
    d.reverseAdjSize = (int *)calloc(node_count, sizeof(int));
    d.tasks_for_summing = 4;
    d.partial_sums = (float *)malloc(d.tasks_for_summing * sizeof(float));

    thr_pool_t *pool = thr_pool_create(4, 16, 0, NULL);
    if (!pool) {
        fprintf(stderr, "Failed to create thread pool\n");
        exit(1);
    }

    parallel_for(pool, &d, OP_INIT_RANKS, d.N, 1000);
    parallel_for(pool, &d, OP_OUTLINKS, d.N, 1000);
    parallel_for(pool, &d, OP_INBOUND_COUNT, d.N, 1000);

    d.reverseAdj = (int **)malloc(node_count * sizeof(int *));
    parallel_for(pool, &d, OP_ALLOC_REVERSE, d.N, 1000);

    d.reverseAdjIndex = (int *)calloc(node_count, sizeof(int));
    parallel_for(pool, &d, OP_FILL_REVERSE, d.N, 1000);

    d.no_outlink_chunk_size = (d.N + d.tasks_for_summing - 1) / d.tasks_for_summing;

    for (int iter = 0; iter < iterations; iter++) {
        parallel_for(pool, &d, OP_SUM_NO_OUTLINKS_INIT, d.tasks_for_summing, d.tasks_for_summing);
        parallel_for(pool, &d, OP_SUM_NO_OUTLINKS_CHUNK, d.N, d.no_outlink_chunk_size);

        /* Reduce the chunk sums into a single contribution from dangling nodes. */
        float global_sum = 0.0f;
        for (int i = 0; i < d.tasks_for_summing; i++)
            global_sum += d.partial_sums[i];
        d.sumB = global_sum / d.N;

        parallel_for(pool, &d, OP_COMPUTE_RANK, d.N, 1000);
        parallel_for(pool, &d, OP_COPY_RANKS, d.N, 1000);
    }

    thr_pool_destroy(pool);

    /* Free reverse adjacency (serial — just free() calls, not compute-bound) */
    for (int i = 0; i < d.N; i++)
        free(d.reverseAdj[i]);

    free(d.reverseAdjIndex);
    free(d.partial_sums);
    free(d.reverseAdjSize);
    free(d.outlinks);
    free(d.newRanks);
    free(d.reverseAdj);
}
