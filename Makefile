CFLAGS = -g -Wall

all: mm-explicit mm-explicit-ao glibc-reuse glibc-reuse40

glibc-reuse: glibc-reuse.c
	$(CC) $(CFLAGS) -o glibc-reuse glibc-reuse.c

# Same program, but b is 40 bytes, so a and b fall into different size classes
glibc-reuse40: glibc-reuse.c
	$(CC) $(CFLAGS) -DSIZE_B=40 -o glibc-reuse40 glibc-reuse.c

# Explicit free list, LIFO insertion
mm-explicit: mm-explicit.c driver.c mm.h
	$(CC) $(CFLAGS) -o mm-explicit mm-explicit.c driver.c

# Explicit free list, address-ordered insertion
mm-explicit-ao: mm-explicit.c driver.c mm.h
	$(CC) $(CFLAGS) -DADDR_ORDER -o mm-explicit-ao mm-explicit.c driver.c

clean:
	rm -f *.o *~ mm-explicit mm-explicit-ao glibc-reuse glibc-reuse40
