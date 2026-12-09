# Makefile — calculatrice scientifique
#   make        : compile le binaire ./calculatrice
#   make run    : compile et lance le mode interactif
#   make test   : compile et lance les tests (tests.txt via run_tests.sh)
#   make clean  : supprime les fichiers générés

CC = gcc
CFLAGS = -O2 -Wall -Wextra -std=c99
LDFLAGS = -lm

all: calculatrice

calculatrice: calculatrice.c
	$(CC) $(CFLAGS) -o calculatrice calculatrice.c $(LDFLAGS)

run: calculatrice
	./calculatrice

test: calculatrice
	./run_tests.sh

clean:
	rm -f calculatrice

.PHONY: all run test clean
