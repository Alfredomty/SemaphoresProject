CC=gcc
CFLAGS=-lrt -pthread

all: barbarian wizard rogue game

barbarian: barbarian.c
	$(CC) barbarian.c  -o barbarian $(CFLAGS)

wizard: wizard.c
	$(CC) wizard.c -o wizard $(CFLAGS)

rogue: rogue.c
	$(CC) rogue.c -o rogue  $(CFLAGS)
game: game.c dungeon.o
	$(CC) game.c dungeon.o -o game $(CFLAGS)

run: game
	./game

clean:
	rm -f game barbarian wizard rogue

