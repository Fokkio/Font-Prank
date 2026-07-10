CC ?= gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Wconversion -Werror -Iinclude

.PHONY: all test clean
all: bin/ttf-prank.exe

bin/ttf-prank.exe: src/main.c src/ttf.c include/ttf.h
	if not exist bin mkdir bin
	$(CC) $(CFLAGS) src/main.c src/ttf.c -o $@

bin/test-ttf.exe: tests/test_ttf.c src/ttf.c include/ttf.h
	if not exist bin mkdir bin
	$(CC) $(CFLAGS) tests/test_ttf.c src/ttf.c -o $@

test: bin/test-ttf.exe
	./bin/test-ttf.exe

clean:
	del /Q bin\ttf-prank.exe bin\test-ttf.exe 2>NUL || exit 0
