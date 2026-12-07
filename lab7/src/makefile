CC = gcc
CFLAGS = -Wall -Wextra -Wpedantic

all: tcpserver tcpclient udpserver udpclient

tcpserver: tcpserver.c
	$(CC) $(CFLAGS) tcpserver.c -o tcpserver

tcpclient: tcpclient.c
	$(CC) $(CFLAGS) tcpclient.c -o tcpclient

udpserver: udpserver.c
	$(CC) $(CFLAGS) udpserver.c -o udpserver

udpclient: udpclient.c
	$(CC) $(CFLAGS) udpclient.c -o udpclient

# Изменение: цель clean удаляет только бинарные файлы lab7.
# Это позволяет не добавлять исполняемые файлы в Git и очищать сборку без лишних действий.
clean:
	rm -f tcpserver tcpclient udpserver udpclient
