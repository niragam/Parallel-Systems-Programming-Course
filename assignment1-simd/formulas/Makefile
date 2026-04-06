CC = gcc
ASM = as
CFLAGS = -mavx -O2 -Wall -fPIC
ASFLAGS = --64
LDFLAGS = -lm -no-pie

OBJS = main.o formula1.o formula2.o

all: program

program: $(OBJS)
	$(CC) $(OBJS) -o program $(LDFLAGS)

main.o: main.c formulas.h
	$(CC) $(CFLAGS) -c main.c

formula1.o: formula1.c formulas.h
	$(CC) $(CFLAGS) -c formula1.c

formula2.o: formula2.s
	$(ASM) $(ASFLAGS) formula2.s -o formula2.o

clean:
	rm -f program *.o

.PHONY: all clean
