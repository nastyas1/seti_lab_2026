#include <arpa/inet.h>
#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char **argv) {
  int sockfd, n;
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  /* Изменение: порт и размер буфера вынесены в аргументы,
     чтобы UDP-сервер запускался на выбранном порту без перекомпиляции. */
  if (argc < 2 || argc > 3) {
    printf("usage: udpserver <port> [buffer_size]\n");
    exit(1);
  }

  int port = atoi(argv[1]);
  int buffer_size = argc == 3 ? atoi(argv[2]) : 1024;
  if (port < 1 || port > 65535 || buffer_size < 1) {
    printf("port must be in 1..65535 and buffer_size must be positive\n");
    exit(1);
  }
  char *mesg = malloc((size_t)buffer_size);
  char ipadr[INET_ADDRSTRLEN];
  if (mesg == NULL) {
    perror("malloc");
    exit(1);
  }
  /* Конец изменения параметров запуска UDP-сервера. */

  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    exit(1);
  }

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons((unsigned short)port);

  if (bind(sockfd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
    perror("bind problem");
    exit(1);
  }
  printf("SERVER starts...\n");

  while (1) {
    socklen_t len = sizeof(cliaddr);

    if ((n = recvfrom(sockfd, mesg, buffer_size, 0,
                      (struct sockaddr *)&cliaddr, &len)) < 0) {
      perror("recvfrom");
      exit(1);
    }
    mesg[n] = 0;

    printf("REQUEST %s      FROM %s : %d\n", mesg,
           inet_ntop(AF_INET, (void *)&cliaddr.sin_addr.s_addr, ipadr, 16),
           ntohs(cliaddr.sin_port));

    if (sendto(sockfd, mesg, n, 0, (struct sockaddr *)&cliaddr, len) < 0) {
      perror("sendto");
      exit(1);
    }
  }
  free(mesg);
}
