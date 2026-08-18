# Nyxium Language - Makefile
# Build with: make
# Run: ./nyxium <file.nyx>

CC = gcc
CFLAGS = -Wall -Wextra -std=c99 -O2
LDFLAGS = -lm

SRC = nyxium/main.c nyxium/lexer.c nyxium/parser.c nyxium/interpreter.c
OUT = nyxium.exe

all: $(OUT)

$(OUT): $(SRC) nyxium/nyxium.h
	$(CC) $(CFLAGS) -o $(OUT) $(SRC) $(LDFLAGS)

clean:
	del /Q $(OUT) 2>nul || rm -f $(OUT)

.PHONY: all clean
