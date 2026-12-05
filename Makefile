C_SOURCES = $(wildcard src/*.c utils/*.c)
HEADERS = $(wildcard src/*.h)
OBJ = $(C_SOURCES:.c=.o)

CFLAGS = -g -O4 -std=c2x -Iutils/include
LFLAGS = -lm
CC=gcc

all: aoc

run: all 
	./aoc

aoc: $(OBJ)
	$(CC) -o $@ $^ $(LFLAGS)

%.o: %.c ${HEADERS}
	$(CC) $(CFLAGS) -c $< -o $@

clean:
	rm -rf src/*.o utils/*.o aoc
