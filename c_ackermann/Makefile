# Ackermann experiments (C).
#   make          build ./build/ackermann
#   make test     build and run the unit tests (with sanitizers)
#   make clean

CC      ?= cc
CFLAGS  ?= -O2
WARN    := -std=c11 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude -I../common/include
LDLIBS  += -lm
SAN     := -fsanitize=address,undefined -fno-omit-frame-pointer

BUILD   := build
LIB_SRC := src/ackermann.c

.PHONY: all test clean

all: $(BUILD)/ackermann

$(BUILD)/ackermann: src/main.c $(LIB_SRC) include/ackermann.h ../common/include/bench.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(WARN) $(CFLAGS) src/main.c $(LIB_SRC) -o $@ $(LDFLAGS) $(LDLIBS)

$(BUILD)/test_ackermann: tests/test_ackermann.c $(LIB_SRC) include/ackermann.h | $(BUILD)
	$(CC) $(CPPFLAGS) $(WARN) -O1 -g $(SAN) tests/test_ackermann.c $(LIB_SRC) -o $@ $(LDFLAGS) $(LDLIBS)

test: $(BUILD)/test_ackermann $(BUILD)/ackermann
	./$(BUILD)/test_ackermann
	./$(BUILD)/ackermann 3 6

$(BUILD):
	mkdir -p $@

clean:
	rm -rf $(BUILD)
