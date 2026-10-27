CC=ccache clang
CXX=ccache clang++
AR=ar
CFLAGS=-O0 -I.
LDFLAGS=
LDLIBS=-lm

.PHONY: test

src=darray.c darray.h array.h

test: ta tb
	@echo 

ta: test/a.c darray.c darray.h
	$(CC) -o ta test/a.c darray.c $(CFLAGS) $(LDFLAGS) $(LDLIBS)

tb: test/b.c array.h
	$(CC) -o tb test/b.c $(CFLAGS) $(LDFLAGS) $(LDLIBS)

clean:
	rm ta.exe
	rm tb.exe