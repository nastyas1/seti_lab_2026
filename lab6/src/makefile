CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic -pthread

all: server client

factorial_mod.o: factorial_mod.c factorial_mod.h
	$(CC) $(CFLAGS) -c factorial_mod.c

server: server.c factorial_mod.o
	$(CC) $(CFLAGS) server.c factorial_mod.o -o server

client: client.c factorial_mod.o
	$(CC) $(CFLAGS) client.c factorial_mod.o -o client

clean:
	rm -f server client factorial_mod.o
