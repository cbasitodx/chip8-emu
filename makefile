CC := cc
PKG_CONFIG := pkg-config

SDL_CFLAGS = $(shell $(PKG_CONFIG) --cflags sdl3)
SDL_LIBS = $(shell $(PKG_CONFIG) --libs sdl3)

CPPFLAGS := -Iheaders
CFLAGS := -std=c11 -Wall -Wextra

TARGET := bin/chip8
SRC := main.c $(wildcard src/core/*.c) $(wildcard src/sdl/*.c)

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p bin
	$(CC) $(CPPFLAGS) $(SDL_CFLAGS) $(CFLAGS) -o $@ $^ $(SDL_LIBS)

clean:
	rm -f $(TARGET)

.PHONY: all clean
