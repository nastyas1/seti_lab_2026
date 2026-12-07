#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  int fd;
  int nread;
  struct sockaddr_in servaddr;

  /* Изменение: размер буфера и адрес сервера теперь задаются аргументами,
     чтобы запуск программы не требовал перекомпиляции при смене параметров. */
  if (argc < 3 || argc > 4) {
    printf("usage: tcpclient <IPaddress> <port> [buffer_size]\n");
    exit(1);
  }

  int port = atoi(argv[2]);
  int buffer_size = argc == 4 ? atoi(argv[3]) : 100;
  if (port < 1 || port > 65535 || buffer_size < 1) {
    printf("port must be in 1..65535 and buffer_size must be positive\n");
    exit(1);
  }
  char *buf = malloc((size_t)buffer_size);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }
  /* Конец изменения аргументов и размера буфера. */

  if ((fd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket creating");
    exit(1);
  }

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) <= 0) {
    perror("bad address");
    exit(1);
  }

  servaddr.sin_port = htons((unsigned short)port);

  if (connect(fd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
    perror("connect");
    exit(1);
  }

  write(1, "Input message to send\n", 22);
  while ((nread = read(0, buf, buffer_size)) > 0) {
    if (write(fd, buf, nread) < 0) {
      perror("write");
      exit(1);
    }
  }

  close(fd);
  free(buf);
  exit(0);
}
