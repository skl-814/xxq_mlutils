CC=clang
AR=ar
CFLAGS=-O1 -Itinyfiledialogs -Iinclude -I./utils
LDFLAGS=-L. -Llib 
LDLIBS= -lraylib -lgdi32 -lwinmm -lComdlg32 -lOle32


all: test aknn bknn a mb mc lrmd

	# pass

asd: asd.c
	$(CC) -o asd asd.c $(CFLAGS) $(LDFLAGS) $(LDLIBS)

test: test.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o test test.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c $(LDFLAGS) $(LDLIBS)

a: a.c utils/smath.c utils/smath.h
	$(CC) -o a a.c $(CFLAGS) utils/smath.c

mb: mb.c utils/matrix.c utils/matrix.h
	$(CC) -o mb mb.c $(CFLAGS) utils/matrix.c

lrmd: lrmd.c utils/matrix.c utils/matrix.h
	$(CC) -o lrmd lrmd.c $(CFLAGS) utils/matrix.c utils/smath.c

aknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o aknn aknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c $(LDFLAGS) $(LDLIBS)

bknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h utils/knn.c utils/knn.h
	$(CC) -o bknn bknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c utils/knn.c $(LDFLAGS) $(LDLIBS)

mc: mc.c utils/matrix.c utils/matrix.h
	$(CC) -o mc mc.c $(CFLAGS) utils/matrix.c

lrmd: lrmd.c utils/matrix.c utils/matrix.h
	$(CC) -o lrmd lrmd.c $(CFLAGS) utils/matrix.c utils/smath.c

aknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o aknn aknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c $(LDFLAGS) $(LDLIBS)

bknn: bknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h utils/knn.c utils/knn.h
	$(CC) -o bknn bknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c utils/knn.c $(LDFLAGS) $(LDLIBS)

lr: libtinyfiledialogs a.c
	$(CC) -o lr a.c $(CFLAGS) $(LDFLAGS) $(LDLIBS) -ltinyfiledialogs

libtinyfiledialogs: tinyfiledialogs/tinyfiledialogs.c
	$(CC) -c tinyfiledialogs/tinyfiledialogs.c $(CFLAGS) -o libtinyfiledialogs.o
	$(AR) rcs libtinyfiledialogs.a libtinyfiledialogs.o

clean:
	rm *.exe
	rm *.a
	rm *.o
