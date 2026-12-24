# Dynamic Top | dtop
# Copyright (c) 2026 - Talha "tal" Ijaz
# Licensed under the GNU General Public License v3.0. See LICENSE file in the project root.
# https://github.com/Talha-Ijaz-Qureshi/dtop

CC ?= gcc
CFLAGS ?= -std=c11 -O2 -Wall -Wextra -Wpedantic
CPPFLAGS += -Iinclude -MMD -MP
PREFIX ?= /usr/local
TARGET := dtop
SRCS := $(wildcard src/*.c)
OBJS := $(patsubst src/%.c,build/%.o,$(SRCS))
DEPS := $(OBJS:.o=.d)

.PHONY: all clean install uninstall

all: $(TARGET)
$(TARGET): $(OBJS)
	    $(CC) $(OBJS) -o $@ $(LDFLAGS)
build/%.o: src/%.c | build
	    $(CC) $(CPPFLAGS) $(CFLAGS) -c $< -o $@
build:
	mkdir -p build
install: $(TARGET)
	    install -Dm755 $(TARGET) $(PREFIX)/bin/$(TARGET)
uninstall:
	    rm -f $(PREFIX)/bin/$(TARGET)
clean:
	    rm -rf build $(TARGET)
-include $(DEPS)
