CC=gcc
CFLAGS=-O3
LINKFLAGS=-Iinclude -Llib -lraylib -lgdi32 -lwinmm

all:
	$(CC) -o main main.c $(CFLAGS) $(LINKFLAGS)
	
clean:
	rm *.exe
	rm *.o