# CampusCompute - OS Level-3 Mini-Project
CC = gcc
CPPFLAGS ?= -D_POSIX_C_SOURCE=200809L -D_DEFAULT_SOURCE
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2 -g
LDFLAGS ?=
LDLIBS ?= -pthread -lrt

TARGET := campuscompute
SOURCES := main.c scheduler.c logger.c ipc.c banker.c worker.c
OBJECTS := $(SOURCES:.c=.o)

.PHONY: all clean check
all: $(TARGET)

$(TARGET): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $(OBJECTS) $(LDLIBS)

%.o: %.c
	$(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@

check: $(TARGET)
	printf 'h\n0\n' | ./$(TARGET)

clean:
	rm -f $(OBJECTS) $(TARGET) campuscompute.log
