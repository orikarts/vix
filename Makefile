# variables
CC = gcc
CFLAGS = -std=c11 -Wall -Wextra -Wpedantic -Werror
LDLIBS = -lncurses
SRCS := $(wildcard src/*.c)
BIN = vix

# targets
build/$(BIN): $(SRCS)
	mkdir -p build
	$(CC) $(CFLAGS) $(SRCS) $(LDLIBS) -o build/$(BIN)

clean:
	rm -rf build
