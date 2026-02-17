CC := cc
CFLAGS := -std=c11 -Wall -Wextra -Werror -g

SRC := $(wildcard src/*.c)
OBJ := $(SRC:.c=.o)

.PHONY: all clean test

all: cbc

cbc: $(OBJ)
	$(CC) $(CFLAGS) -o $@ $(OBJ)

src/%.o: src/%.c
	$(CC) $(CFLAGS) -c -o $@ $<

clean:
	rm -f cbc $(OBJ)
	rm -rf .tmp-tests

test: cbc
	./tests/run_tests.sh
