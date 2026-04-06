CC = gcc
CFLAGS = -Wall -O2 -pthread
OBJ = main.o graph.o pagerank.o thr_pool.o
TARGET = pagerank

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $(TARGET) $(OBJ)

main.o: main.c graph.h pagerank.h
	$(CC) $(CFLAGS) -c main.c

graph.o: graph.c graph.h
	$(CC) $(CFLAGS) -c graph.c

pagerank.o: pagerank.c pagerank.h graph.h thr_pool.h
	$(CC) $(CFLAGS) -c pagerank.c

thr_pool.o: thr_pool.c thr_pool.h
	$(CC) $(CFLAGS) -c thr_pool.c

clean:
	rm -f $(OBJ) $(TARGET)

.PHONY: all clean
