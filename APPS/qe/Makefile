CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

qe: editor.c terminal.c terminal.h
	$(CC) $(CFLAGS) editor.c terminal.c -o qe

clean:
	rm -f qe
.PHONY: clean
