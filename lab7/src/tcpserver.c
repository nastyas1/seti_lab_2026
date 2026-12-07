#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char *argv[]) {
  const size_t kSize = sizeof(struct sockaddr_in);

  int lfd, cfd;
  int nread;
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  /* Изменение: порт и размер буфера вынесены в аргументы,
     чтобы сервер запускался с разными параметрами без изменения исходника. */
  if (argc < 2 || argc > 3) {
    printf("usage: tcpserver <port> [buffer_size]\n");
    exit(1);
  }

  int port = atoi(argv[1]);
  int buffer_size = argc == 3 ? atoi(argv[2]) : 100;
  if (port < 1 || port > 65535 || buffer_size < 1) {
    printf("port must be in 1..65535 and buffer_size must be positive\n");
    exit(1);
  }
  char *buf = malloc((size_t)buffer_size);
  if (buf == NULL) {
    perror("malloc");
    exit(1);
  }
  /* Конец изменения параметров запуска сервера. */

  if ((lfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    exit(1);
  }

  memset(&servaddr, 0, kSize);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((unsigned short)port);

  if (bind(lfd, (struct sockaddr *)&servaddr, kSize) < 0) {
    perror("bind");
    exit(1);
  }

  if (listen(lfd, 5) < 0) {
    perror("listen");
    exit(1);
  }

  while (1) {
    unsigned int clilen = kSize;

    if ((cfd = accept(lfd, (struct sockaddr *)&cliaddr, &clilen)) < 0) {
      perror("accept");
      exit(1);
    }
    printf("connection established\n");

    while ((nread = read(cfd, buf, buffer_size)) > 0) {
      write(1, buf, nread);
    }

    if (nread == -1) {
      perror("read");
      exit(1);
    }
    close(cfd);
  }
  free(buf);
}
