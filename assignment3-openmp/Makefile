CC = gcc
CFLAGS = -Wall -Wextra -O2 -fopenmp
LDFLAGS = -lm
TARGET_FILTER = gaussian_filter

all: $(TARGET_FILTER) binary_tree.o

$(TARGET_FILTER): main.o gaussian_filter.o
	$(CC) $(CFLAGS) main.o gaussian_filter.o -o $(TARGET_FILTER) $(LDFLAGS)

main.o: main.c gaussian_filter.h
	$(CC) $(CFLAGS) -c main.c

gaussian_filter.o: gaussian_filter.c gaussian_filter.h stb_image.h stb_image_write.h
	$(CC) $(CFLAGS) -c gaussian_filter.c

binary_tree.o: binary_tree.c binary_tree.h
	$(CC) $(CFLAGS) -c binary_tree.c

clean:
	rm -f *.o $(TARGET_FILTER)

.PHONY: all clean
