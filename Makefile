CC=clang
CXX=clang++
AR=ar
CFLAGS=-O1 -I./tinyfiledialogs -I./include -I./utils
LDFLAGS=-L. -Llib 
LDLIBS= -lraylib -lgdi32 -lwinmm -lComdlg32 -lOle32

.PHONY: lr mtest knn

all: lr mtest knn    

	# pass

lr: a lrmd lr_test teacher_LR
	@echo "build test code for lr"

mtest: mb mc
	@echo "build test code for matrix maths"

knn: aknn bknn
	@echo "build test code for knn"

asd: asd.c
	$(CC) -o asd asd.c $(CFLAGS) $(LDFLAGS) $(LDLIBS)

aknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h 
	$(CC) -o aknn aknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c $(LDFLAGS) $(LDLIBS)

bknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h utils/knn.c utils/knn.h utils/geometry.c utils/geometry.h utils/util.c utils/util.h
	$(CC) -o bknn bknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c utils/knn.c utils/geometry.c utils/util.c $(LDFLAGS) $(LDLIBS)

lr_test: lr_test.c utils/smath.c utils/smath.h utils/dataset.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o lr_test lr_test.c $(CFLAGS) utils/smath.c utils/dataset.c utils/plot.c $(LDFLAGS) $(LDLIBS)

a: a.c utils/smath.c utils/smath.h
	$(CC) -o a a.c $(CFLAGS) utils/smath.c

mb: mb.c utils/matrix.c utils/matrix.h
	$(CC) -o mb mb.c $(CFLAGS) utils/matrix.c

mc: mc.c utils/matrix.c utils/matrix.h
	$(CC) -o mc mc.c $(CFLAGS) utils/matrix.c

lrmd: lrmd.c utils/matrix.c utils/matrix.h
	$(CC) -o lrmd lrmd.c $(CFLAGS) utils/matrix.c utils/smath.c

teacher_LR: libtinyfiledialogs LR.cpp
	$(CXX) -o LR LR.cpp $(CFLAGS) $(LDFLAGS) -ltinyfiledialogs $(LDLIBS)


libtinyfiledialogs: tinyfiledialogs/tinyfiledialogs.c
	$(CC) -c tinyfiledialogs/tinyfiledialogs.c $(CFLAGS) -o libtinyfiledialogs.o
	$(AR) rcs libtinyfiledialogs.a libtinyfiledialogs.o

clean:
	rm *.exe
	rm *.a
	rm *.o