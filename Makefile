CC=gcc
CFLAGS=-std=c11 -DUNICODE -D_UNICODE -Iinclude -Wall -Wextra -pedantic
LIBS=-lcomctl32

all: build/election.exe

build:
	if not exist build mkdir build

build/election.exe: build src/*.c include/*.h | build
	$(CC) $(CFLAGS) -mwindows src/main.c src/app.c src/storage.c src/election.c src/gui.c src/sha256.c -o $@ $(LIBS)

build/test_election.exe: build tests/*.c src/election.c src/storage.c src/app.c src/sha256.c include/*.h | build
	$(CC) $(CFLAGS) tests/test_election.c src/election.c src/storage.c src/app.c src/sha256.c -o $@ $(LIBS)

test: build/test_election.exe
	build\test_election.exe

clean:
	rmdir /s /q build 2>NUL
