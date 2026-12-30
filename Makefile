
CC=gcc
CFLAGS=-g -Wall -D_FILE_OFFSET_BITS=64 -IallocatorAssingment
LDFLAGS=-lfuse -lpthread 

OBJ=memfs.o node.o dir.o statistics.o locks.o allocatorAssingment/allocator.o

%.o: %.c
	$(CC) -c $(CFLAGS) $< -o $@

memfs: $(OBJ)
	$(CC) $(OBJ) $(LDFLAGS) -o memfs

.PHONY: clean
clean:
	rm -f $(OBJ) memfs

