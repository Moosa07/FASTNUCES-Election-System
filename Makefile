CC ?= gcc
CFLAGS ?= -std=c11 -O2 -DUNICODE -D_UNICODE -Iinclude -Wall -Wextra -pedantic
GUI_LIBS = -lcomctl32
APP_SOURCES = src/main.c src/app.c src/storage.c src/election.c src/gui.c src/sha256.c

.PHONY: all test clean

all: build/election.exe

build:
	mkdir -p build

build/election.exe: $(APP_SOURCES) include/app.h | build
	$(CC) $(CFLAGS) -static -mwindows $(APP_SOURCES) -o $@ $(GUI_LIBS)

build/test_election.exe: tests/test_election.c src/app.c src/storage.c src/election.c src/sha256.c include/app.h | build
	$(CC) $(CFLAGS) -Werror tests/test_election.c src/app.c src/storage.c src/election.c src/sha256.c -o $@

test: build/test_election.exe
	mkdir -p build/test-work
	cd build/test-work && ../test_election.exe

clean:
	rm -rf build
