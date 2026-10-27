CC=ccache clang
CXX=ccache clang++
AR=ar
CFLAGS=-O3 -I./tinyfiledialogs -I./include -I./utils -Wall
LDFLAGS=-L. -Llib 
LDLIBS= -lraylib -lgdi32 -lwinmm -lComdlg32 -lOle32 -lm

.PHONY: lr mtest knn mystd clean kmeans km op gui plot_test pt

all: lr mtest knn kmeans day1_main mystd op gui plot_test
	@echo
	@echo "# build all"



lr: a lrmd lr_test teacher_LR alr blr
	@echo
	@echo "# build test code for lr"

a: a.c utils/smath.c utils/smath.h
	$(CC) -o a a.c $(CFLAGS) utils/smath.c $(LDFLAGS) $(LDLIBS)

lrmd: lrmd.c utils/matrix.c utils/matrix.h
	$(CC) -o lrmd lrmd.c $(CFLAGS) utils/smath.c $(LDFLAGS) $(LDLIBS)

lr_test: lr_test.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o lr_test lr_test.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/matrix.c utils/plot.c $(LDFLAGS) $(LDLIBS)

alr: alr.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o alr alr.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/matrix.c utils/plot.c $(LDFLAGS) $(LDLIBS)

blr: blr.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h
	$(CC) -o blr blr.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/matrix.c utils/plot.c $(LDFLAGS) $(LDLIBS)

teacher_LR: libtinyfiledialogs LR.cpp
	$(CXX) -o LR LR.cpp $(CFLAGS) $(LDFLAGS) -ltinyfiledialogs $(LDLIBS)

lr_clean:
	rm a.exe
	rm lrmd.exe
	rm LR.exe
	rm alr.exe
	rm blr.exe



games: day1_main
	@echo
	@echo "# build for day1's small game"

day1_main: day1_main.c
	$(CC) -o day1_main day1_main.c $(CFLAGS) $(LDFLAGS) $(LDLIBS)

games_clean:
	rm day1_main.exe



asd: asd.c
	$(CC) -o asd asd.c $(CFLAGS) $(LDFLAGS) $(LDLIBS) 

asd_clean:
	rm asd.exe

knn: aknn bknn cknn dknn eknn
	@echo
	@echo "# build test code for knn"

aknn: aknn.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h 
	$(CC) -o aknn aknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c $(LDFLAGS) $(LDLIBS)

bknn: bknn.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/random.h utils/dataset.h utils/plot.c utils/plot.h utils/knn.c utils/knn.h utils/geometry.c utils/geometry.h utils/util.c utils/util.h
	$(CC) -o bknn bknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c utils/knn.c utils/geometry.c utils/util.c $(LDFLAGS) $(LDLIBS)

cknn: cknn.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/matrix.c utils/matrix.h utils/geometry.c utils/geometry.h
	$(CC) -o cknn cknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c  utils/geometry.c $(LDFLAGS) $(LDLIBS)

dknn: dknn.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/matrix.c utils/matrix.h utils/geometry.c utils/geometry.h
	$(CC) -o dknn dknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c  utils/geometry.c $(LDFLAGS) $(LDLIBS)

eknn: eknn.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/matrix.c utils/matrix.h utils/geometry.c utils/geometry.h
	$(CC) -o eknn eknn.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c  utils/geometry.c $(LDFLAGS) $(LDLIBS)

knn_clean:
	rm aknn.exe
	rm bknn.exe
	rm cknn.exe
	rm dknn.exe
	rm eknn.exe

km: kmeans

kmeans: akmeans bkmeans
	@echo
	@echo "# build test code for kmeans"

akmeans: akmeans.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/geometry.c utils/geometry.h
	$(CC) -o akmeans akmeans.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c utils/geometry.c $(LDFLAGS) $(LDLIBS)

bkmeans: bkmeans.c utils/smath.c utils/smath.h utils/dataset.c utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/geometry.c utils/geometry.h
	$(CC) -o bkmeans bkmeans.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/plot.c utils/matrix.c utils/geometry.c $(LDFLAGS) $(LDLIBS)


kmeans_clean:
	rm akmeans.exe



mtest: mb mc
	@echo
	@echo "build test code for matrix maths"

mb: matrix/test/mb.c matrix/matrix.c matrix/matrix.h
	$(CC) -o matrix/test/mb matrix/test/mb.c $(CFLAGS) matrix/matrix.c $(LDFLAGS) $(LDLIBS)

mc: matrix/test/mc.c matrix/matrix.c matrix/matrix.h
	$(CC) -o matrix/test/mc matrix/test/mc.c $(CFLAGS) matrix/matrix.c $(LDFLAGS) $(LDLIBS)

mtest_clean:
	rm matrix/test/mb.exe
	rm matrix/test/mc.exe

# 	rm matrix/*.a
# 	rm matrix/*.o
# 	rm matrix/test/*.o
# 	rm matrix/test/*.a

op: ourproj
	@echo

ourproj: proj_a proj_b proj_c
	@echo
	@echo "build our proj"

proj_a: ourproj/a.c utils/smath.c utils/smath.h utils/regression.c utils/regression.h
	$(CC) ourproj/a.c -o ourproj/opa $(CFLAGS) utils/regression.c utils/smath.c utils/matrix.c utils/geometry.c $(LDFLAGS) $(LDLIBS)

proj_b: ourproj/b.c utils/smath.c utils/smath.h utils/regression.c utils/regression.h
	$(CC) ourproj/b.c -o ourproj/opb $(CFLAGS) utils/dataset.c utils/random.c utils/regression.c utils/smath.c utils/matrix.c utils/geometry.c $(LDFLAGS) $(LDLIBS)

proj_c: ourproj/c.c utils/smath.c utils/smath.h utils/regression.c utils/regression.h utils/plot.h utils/plot.c
	$(CC) ourproj/c.c -o ourproj/opc $(CFLAGS) utils/dataset.c utils/random.c utils/regression.c utils/smath.c utils/matrix.c utils/geometry.c utils/plot.c $(LDFLAGS) $(LDLIBS)


ourproj_clean:
	rm ourproj/opa.exe
	rm ourproj/opb.exe
	rm ourproj/opc.exe


libtinyfiledialogs: tinyfiledialogs/tinyfiledialogs.c
	$(CC) -c tinyfiledialogs/tinyfiledialogs.c $(CFLAGS) -o libtinyfiledialogs.o
	$(AR) rcs libtinyfiledialogs.a libtinyfiledialogs.o

libtinyfiledialogs_clean:
	rm libtinyfiledialogs.a
	rm libtinyfiledialogs.o


mystd: myprintf
	@echo
	@echo "# build mystd"

myprintf: mystd/mprintf.c
	$(CC) -o mystd/mprintf mystd/mprintf.c $(CFLAGS)

mystd_clean:
	rm mystd/mprintf.exe

# 	rm mystd/*.a
# 	rm mystd/*.o


gui: plot
	@echo build for gui

plot: gui/plot.c 
	$(CC) gui/plot.c -o gui/plot $(CFLAGS) $(LDFLAGS) $(LDLIBS)

gui_clean:
	rm plot.exe


pt: plot_test

plot_test: plot_a plot_b
	@echo "build for plot test"

plot_deps=utils/plot.c utils/matrix.c utils/smath.c utils/dataset.c utils/random.c

plot_a: $(plot_deps)
	$(CC) -o plota plot_a.c $(plot_deps) $(CFLAGS) $(LDFLAGS) $(LDLIBS)

plot_b: $(plot_deps)
	$(CC) -o plotb plot_b.c $(plot_deps) $(CFLAGS) $(LDFLAGS) $(LDLIBS)

plot_test_clean:
	rm plota.exe
	rm plotb.exe



clean: lr_clean games_clean knn_clean kmeans_clean mtest_clean mystd_clean ourproj_clean gui_clean plot_test_clean
	@echo
	@echo "# clean built binaries"
# 	rm *.exe
# 	rm *.a
# 	rm *.o


abc: abc/main.c utils/smath.c utils/smath.h utils/dataset.c utils/random.h utils/random.c utils/dataset.h utils/plot.c utils/plot.h utils/matrix.c utils/matrix.h utils/geometry.c utils/geometry.h
	$(CC) -o abc/main abc/main.c $(CFLAGS) utils/smath.c utils/dataset.c utils/random.c utils/matrix.c utils/plot.c utils/geometry.c $(LDFLAGS) $(LDLIBS)

abc_clean:
	rm abc/main.exe