CC := cc
CFLAGS := -std=c11 -Wall -Wextra -Iheaders

TARGET := bin/chip8
SRC := main.c $(wildcard src/*.c)

all: $(TARGET)

$(TARGET): $(SRC)
	mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $^

clean:
	rm -f $(TARGET)

.PHONY: all clean
