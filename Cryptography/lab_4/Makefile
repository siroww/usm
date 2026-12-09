# Lab 4 - criptografie post-cuantica
# Linux/macOS:  make          ->  ./crypto
# Windows MinGW: mingw32-make CC=gcc  ->  crypto.exe   (EXE se detecteaza automat din $(OS))

CC      ?= gcc
CFLAGS  ?= -std=c99 -O2 -Wall -Wextra -pedantic

ifeq ($(OS),Windows_NT)
EXE := .exe
RM  := del /Q
else
EXE :=
RM  := rm -f
endif

TARGET := bin/crypto$(EXE)
SRCS   := src/main.c \
          src/core/vars.c src/core/common.c src/core/keccak.c \
          src/kex/x25519.c src/kex/mlkem.c \
          src/signatures/mldsa.c src/signatures/slhdsa.c src/signatures/lms.c \
          src/archive/arch.c \
          src/elgamal/elgamal.c src/elgamal/ec_elgamal.c
OBJS   := $(patsubst src/%.c,build/%.o,$(SRCS))
INCLUDES := -Iinclude/core -Iinclude/kex -Iinclude/signatures -Iinclude/archive -Iinclude/elgamal

all: $(TARGET)

$(TARGET): $(OBJS)
	@mkdir -p bin
	$(CC) $(CFLAGS) -o $@ $(OBJS)

build/%.o: src/%.c
	@mkdir -p $(dir $@)
	$(CC) $(CFLAGS) $(INCLUDES) -c $< -o $@

clean:
	$(RM) $(OBJS) $(TARGET)
	$(RM) build/*.o

.PHONY: all clean
