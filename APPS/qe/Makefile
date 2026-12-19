CC = cc
CFLAGS = -std=c11 -O2 -Wall -Wextra -Wpedantic

qe: editor.c terminal.c terminal.h syntax.c syntax.h config.c config.h
	$(CC) $(CFLAGS) editor.c terminal.c syntax.c config.c -o qe

clean:
	rm -f qe
.PHONY: clean
