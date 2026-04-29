CC = gcc
ASM = nasm
CFLAGS = -Wall -Wextra -std=c11 -fPIC
ASMFLAGS = -f elf64
LDFLAGS = -shared -fPIC

LIBRARY = libdice.so
TARGET = dice_game
OBJECTS = dice.o

.PHONY: all clean

all: $(LIBRARY) $(TARGET)

$(LIBRARY): $(OBJECTS)
	$(CC) $(LDFLAGS) -o $@ $^

$(TARGET): main.c $(LIBRARY)
	$(CC) $(CFLAGS) -o $@ main.c -L. -ldice -Wl,-rpath=.

%.o: %.asm
	$(ASM) $(ASMFLAGS) $< -o $@

clean:
	rm -f $(TARGET) $(OBJECTS) $(LIBRARY)