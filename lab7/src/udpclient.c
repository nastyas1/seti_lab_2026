#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
#include <sys/types.h>
#include <unistd.h>

int main(int argc, char **argv) {
  int sockfd, n;
  struct sockaddr_in servaddr;

  /* Изменение: IP, порт и размер буфера принимаются аргументами,
     поэтому обе стороны UDP-приложения можно запускать с произвольными параметрами. */
  if (argc < 3 || argc > 4) {
    printf("usage: udpclient <IPaddress of server> <port> [buffer_size]\n");
    exit(1);
  }

  int port = atoi(argv[2]);
  int buffer_size = argc == 4 ? atoi(argv[3]) : 1024;
  if (port < 1 || port > 65535 || buffer_size < 1) {
    printf("port must be in 1..65535 and buffer_size must be positive\n");
    exit(1);
  }
  char *sendline = malloc((size_t)buffer_size);
  char *recvline = malloc((size_t)buffer_size + 1);
  if (sendline == NULL || recvline == NULL) {
    perror("malloc");
    free(sendline);
    free(recvline);
    exit(1);
  }
  /* Конец изменения аргументов UDP-клиента. */

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons((unsigned short)port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) < 0) {
    perror("inet_pton problem");
    exit(1);
  }
  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    exit(1);
  }

  write(1, "Enter string\n", 13);

  while ((n = read(0, sendline, buffer_size)) > 0) {
    if (sendto(sockfd, sendline, n, 0, (struct sockaddr *)&servaddr,
               sizeof(servaddr)) == -1) {
      perror("sendto problem");
      exit(1);
    }

    int received = recvfrom(sockfd, recvline, buffer_size, 0, NULL, NULL);
    if (received == -1) {
      perror("recvfrom problem");
      exit(1);
    }

    /* Изменение: полученные байты завершаются нулем,
       чтобы строка корректно выводилась через printf и не читала лишнюю память. */
    recvline[received] = '\0';
    printf("REPLY FROM SERVER= %s\n", recvline);
    /* Конец изменения обработки ответа сервера. */
  }
  close(sockfd);
  free(sendline);
  free(recvline);
}
