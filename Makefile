CC      ?= gcc
CFLAGS  := -Wall -Wextra -std=c11 -O2 -Iinclude
LDFLAGS := -lm

SRCS    := src/vec2.c src/body.c src/collision.c src/world.c
TEST    := tests/test_physics.c
SANDBOX := examples/sandbox_win32.c

ifeq ($(OS),Windows_NT)
    TEST_TARGET    := test_physics.exe
    SANDBOX_TARGET := sandbox.exe
    ALL_TARGETS    := $(TEST_TARGET) $(SANDBOX_TARGET)
else
    TEST_TARGET    := test_physics
    ALL_TARGETS    := $(TEST_TARGET)
endif

.PHONY: all test run clean

all: $(ALL_TARGETS)

$(TEST_TARGET): $(SRCS) $(TEST)
	$(CC) $(CFLAGS) $(SRCS) $(TEST) $(LDFLAGS) -o $(TEST_TARGET)

$(SANDBOX_TARGET): $(SRCS) $(SANDBOX)
	$(CC) $(CFLAGS) $(SRCS) $(SANDBOX) -lgdi32 $(LDFLAGS) -o $(SANDBOX_TARGET)

test: $(TEST_TARGET)
	./$(TEST_TARGET)

run: $(SANDBOX_TARGET)
	./$(SANDBOX_TARGET)

clean:
ifeq ($(findstring sh.exe,$(SHELL)),sh.exe)
	rm -f $(TEST_TARGET) $(SANDBOX_TARGET)
else ifeq ($(OS),Windows_NT)
	cmd /C "if exist $(TEST_TARGET) del /Q /F $(TEST_TARGET) & if exist $(SANDBOX_TARGET) del /Q /F $(SANDBOX_TARGET)"
else
	rm -f $(TEST_TARGET) $(SANDBOX_TARGET)
endif
