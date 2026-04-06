CC = gcc
CFLAGS = -mavx2 -O2 -Wall -Wextra -std=c11
SRCS = main.c b64.c hamming.s
OBJS = main.o b64.o hamming.o
TARGET = main

all: $(TARGET)

$(TARGET): $(OBJS)
	$(CC) $(CFLAGS) $(OBJS) -o $(TARGET)

main.o: main.c libstr.h
	$(CC) $(CFLAGS) -c main.c -o main.o

b64.o: b64.c
	$(CC) $(CFLAGS) -c b64.c -o b64.o

hamming.o: hamming.s
	$(CC) $(CFLAGS) -c hamming.s -o hamming.o

clean:
	rm -f $(OBJS) $(TARGET)

.PHONY: all clean
