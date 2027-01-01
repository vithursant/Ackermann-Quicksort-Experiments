# Quicksort experiments (C).
#   make          build ./build/quicksort
#   make test     build and run the unit tests (with sanitizers)
#   make clean

CC      ?= cc
CFLAGS  ?= -O2
WARN    := -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude -I../common/include
LDLIBS  += -lm
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD   := build
LIB_SRC := src/quicksort.c src/gen_input.c
HEADERS := include/quicksort.h include/gen_input.h

.PHONY: all test clean

all: $(BUILD)/quicksort

$(BUILD)/quicksort: src/main.c $(LIB_SRC) $(HEADERS) ../common/include/bench.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(WARN) $(CFLAGS) src/main.c $(LIB_SRC) -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD)/test_quicksort: tests/test_quicksort.c $(LIB_SRC) $(HEADERS) | $(BUILD)
	$(CC) $(CPPFLAGS) $(WARN) -O1 -g $(SAN) tests/test_quicksort.c $(LIB_SRC) -o $@ $(LDFLAGS) $(LDLIBS)

test: $(BUILD)/test_quicksort $(BUILD)/quicksort
	./$(BUILD)/test_quicksort
	./$(BUILD)/quicksort -t 2 -n 10000

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
