# mysh - build and helper targets.
#
#   make          build ./mysh
#   make run      build and start the shell
#   make test     build and run tests/run_tests.sh
#   make debug    rebuild with AddressSanitizer and UBSan
#   make valgrind run the shell under Valgrind
#   make clean    remove objects and the binary
#
# `make install` is optional; it copies the binary to /usr/local/bin.
# Do not use mysh as a login shell (see README).

CC       ?= cc
CFLAGS   ?= -std=c11 -D_POSIX_C_SOURCE=200809L -Wall -Wextra -g
CPPFLAGS += -Iinclude
PREFIX   ?= /usr/local

SRC     := $(wildcard src/*.c)
OBJ     := $(SRC:.c=.o)
HEADERS := $(wildcard include/*.h)
TARGET  := mysh

all: $(TARGET)

$(TARGET): $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c $(HEADERS)
	$(CC) $(CFLAGS) $(CPPFLAGS) -c -o $@ $<

run: $(TARGET)
	./$(TARGET)

test: $(TARGET)
	./tests/run_tests.sh

debug:
	$(CC) $(CFLAGS) -fsanitize=address,undefined $(CPPFLAGS) -o mysh-debug $(SRC)

valgrind: $(TARGET)
	valgrind --leak-check=full --child-silent-after-fork=yes ./$(TARGET)

install: $(TARGET)
	install -d $(DESTDIR)$(PREFIX)/bin
	install -m 0755 $(TARGET) $(DESTDIR)$(PREFIX)/bin/mysh

uninstall:
	rm -f $(DESTDIR)$(PREFIX)/bin/mysh

clean:
	rm -f $(OBJ) $(TARGET) mysh-debug

.PHONY: all run test debug valgrind install uninstall clean
