#include "graph.h"

node *createNode(vertex v) {
    node *newNode = (node *)malloc(sizeof(node));
    if (!newNode) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
    newNode->v = v;
    newNode->next = NULL;
    return newNode;
}

Graph *createGraph(int vertices) {
    Graph *graph = (Graph *)malloc(sizeof(Graph));
    if (!graph) {
        fprintf(stderr, "Memory allocation failed\n");
        exit(1);
    }
    graph->numVertices = vertices;
    graph->adjacencyLists = (node **)calloc(vertices, sizeof(node *));
    if (!graph->adjacencyLists) {
        fprintf(stderr, "Memory allocation failed\n");
        free(graph);
        exit(1);
    }
    return graph;
}

void addEdge(Graph *graph, vertex source, vertex destination) {
    node *newNode = createNode(destination);
    newNode->next = graph->adjacencyLists[source];
    graph->adjacencyLists[source] = newNode;
}

void freeGraph(Graph *graph) {
    if (!graph) return;
    for (unsigned int i = 0; i < graph->numVertices; i++) {
        node *current = graph->adjacencyLists[i];
        while (current) {
            node *tmp = current;
            current = current->next;
            free(tmp);
        }
    }
    free(graph->adjacencyLists);
    free(graph);
}
