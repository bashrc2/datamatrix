APP=datamatrix
PREFIX?=/usr/local

all:
	gcc -Wall -std=c23 -pedantic -Ofast -o ${APP} -Isrc src/*.c -lm -fopenmp -frandom-seed=src/main.c

debug:
	gcc -Wall -Wconversion -std=c23 -pedantic -g -o ${APP} -Isrc src/*.c -lm -fopenmp -frandom-seed=src/main.c

clean:
	rm -f src/*.plist ${APP} *.png *.svg src/*.orig *.aux *.out *.gz *.pdf *.log

style:
	astyle src/*.c

install:
	mkdir -p ${DESTDIR}${PREFIX}/bin
	cp ${APP} ${DESTDIR}${PREFIX}/bin
	mkdir -m 755 -p ${DESTDIR}${PREFIX}/share/man/man1
	cp man/${APP}.1.gz ${DESTDIR}${PREFIX}/share/man/man1

uninstall:
	rm ${DESTDIR}${PREFIX}/bin/${APP}
	rm ${DESTDIR}${PREFIX}/share/man/man1/man/${APP}.1.gz
