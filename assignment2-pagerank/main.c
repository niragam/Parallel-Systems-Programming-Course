/*
 * Sample program that builds a small directed graph and runs PageRank.
 *
 * Graph (6 nodes):
 *   0 -> 1, 2
 *   1 -> 2
 *   2 -> 0
 *   3 -> 0, 2
 *   4 -> 5
 *   5 -> 0, 4
 */

#include <stdio.h>
#include <stdlib.h>
#include "graph.h"
#include "pagerank.h"

int main(void) {
    int N = 6;
    Graph *g = createGraph(N);

    addEdge(g, 0, 1);
    addEdge(g, 0, 2);
    addEdge(g, 1, 2);
    addEdge(g, 2, 0);
    addEdge(g, 3, 0);
    addEdge(g, 3, 2);
    addEdge(g, 4, 5);
    addEdge(g, 5, 0);
    addEdge(g, 5, 4);

    float *ranks = (float *)malloc(N * sizeof(float));

    printf("Running PageRank (20 iterations)...\n");
    PageRank(g, 20, ranks);

    printf("\nResults:\n");
    for (int i = 0; i < N; i++) {
        printf("  Node %d: %.6f\n", i, ranks[i]);
    }

    float sum = 0;
    for (int i = 0; i < N; i++) sum += ranks[i];
    printf("\nSum of ranks: %.6f (should be ~1.0)\n", sum);

    free(ranks);
    freeGraph(g);
    return 0;
}
