CC ?= cc

TARGET := A078113
SRC := A078113.c

MANDATORY_WARN := -Wall -Wextra -Wpedantic -Wshadow -Wconversion -Wdouble-promotion -Wformat=2
ARCH ?= native
TUNE ?= $(ARCH)
ARCH_FLAGS := -march=$(ARCH) -mtune=$(TUNE)

PROD_CFLAGS := -std=c17 -O3 -flto -funroll-loops -fomit-frame-pointer $(ARCH_FLAGS)
SAN_CFLAGS := -std=c17 -O1 -g $(MANDATORY_WARN) -fsanitize=address,undefined

override CFLAGS := $(PROD_CFLAGS) $(MANDATORY_WARN) $(EXTRA_CFLAGS)
override SANITIZER_CFLAGS := $(SAN_CFLAGS) $(EXTRA_SAN_CFLAGS)

SAN_RUN_ENV ?= ASAN_OPTIONS=detect_leaks=0
VALIDATION_DIR ?= ../validation
SMOKE_DIR := $(VALIDATION_DIR)/smoke_segment
EMPTY_DIR := $(VALIDATION_DIR)/empty_segment
SMOKE_SAN_DIR := $(VALIDATION_DIR)/smoke_segment_san

.PHONY: all test quick-test self-test classify-smoke smoke-segment empty-segment sanitize clean

all: $(TARGET)

$(TARGET): $(SRC)
	$(CC) $(CFLAGS) -o $@ $< -lgmp

$(TARGET)_san: $(SRC)
	$(CC) $(SANITIZER_CFLAGS) -o $@ $< -lgmp

self-test: $(TARGET)
	./$(TARGET) self-test

classify-smoke: $(TARGET)
	./$(TARGET) classify 2 512 | grep 'status=HIT method=two_cycle'
	./$(TARGET) classify 3 512 | grep 'status=MISS method=tail_bound'
	./$(TARGET) classify 4 512 | grep 'status=MISS method=two_cycle'

smoke-segment: $(TARGET)
	rm -rf $(SMOKE_DIR)
	./$(TARGET) segment 1 2000 128 $(SMOKE_DIR) --force
	test -s $(SMOKE_DIR)/completed_segments.tsv
	test -s $(SMOKE_DIR)/segment_00000000000000000001_00000000000000002000.json
	test -s $(SMOKE_DIR)/hits_00000000000000000001_00000000000000002000.tsv

empty-segment: $(TARGET)
	rm -rf $(EMPTY_DIR)
	./$(TARGET) segment 3 5 128 $(EMPTY_DIR) --force
	test -s $(EMPTY_DIR)/completed_segments.tsv
	test -s $(EMPTY_DIR)/segment_00000000000000000003_00000000000000000005.json
	test -f $(EMPTY_DIR)/hits_00000000000000000003_00000000000000000005.tsv

quick-test: self-test classify-smoke smoke-segment empty-segment

test: quick-test
	./$(TARGET) scan 5242878 15242877 512

sanitize: $(TARGET)_san
	$(SAN_RUN_ENV) ./$(TARGET)_san self-test
	rm -rf $(SMOKE_SAN_DIR)
	$(SAN_RUN_ENV) ./$(TARGET)_san segment 1 2000 128 $(SMOKE_SAN_DIR) --force

clean:
	rm -f $(TARGET) $(TARGET)_san
	rm -rf $(SMOKE_DIR) $(EMPTY_DIR) $(SMOKE_SAN_DIR)
