#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

#include <pthread.h>

#include "factorial_mod.h"

struct FactorialArgs {
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
};

uint64_t Factorial(const struct FactorialArgs *args) {
  uint64_t ans = 1;

  // BEGIN: added factorial range calculation
  // This calculates only the received interval and uses modulo-safe
  // multiplication so that values do not overflow during multiplication.
  if (args->mod == 0)
    return 0;
  if (args->begin > args->end)
    return 1;

  for (uint64_t i = args->begin; i <= args->end; i++) {
    ans = MultModulo(ans, i % args->mod, args->mod);
    if (i == UINT64_MAX)
      break;
  }
  // END: added factorial range calculation

  return ans;
}

void *ThreadFactorial(void *args) {
  struct FactorialArgs *fargs = (struct FactorialArgs *)args;
  fargs->result = Factorial(fargs);
  return NULL;
}

// BEGIN: exact TCP send helper
// send() may transfer fewer bytes, so this loop is needed to send the full reply.
static bool SendAll(int socket_fd, const char *buffer, size_t size) {
  size_t sent = 0;
  while (sent < size) {
    ssize_t current = send(socket_fd, buffer + sent, size - sent, 0);
    if (current <= 0)
      return false;
    sent += (size_t)current;
  }
  return true;
}
// END: exact TCP send helper

// BEGIN: exact TCP receive helper
// recv() may return a short packet even when the sender supplied all bytes.
static bool ReceiveAll(int socket_fd, char *buffer, size_t size) {
  size_t received = 0;
  while (received < size) {
    ssize_t current = recv(socket_fd, buffer + received, size - received, 0);
    if (current <= 0)
      return false;
    received += (size_t)current;
  }
  return true;
}
// END: exact TCP receive helper

int main(int argc, char **argv) {
  int tnum = -1;
  int port = -1;

  while (true) {
    static struct option options[] = {{"port", required_argument, 0, 0},
                                      {"tnum", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        port = atoi(optarg);
        // BEGIN: validate server port
        // Rejecting invalid values prevents binding to a port outside TCP range.
        if (port <= 0 || port > 65535) {
          fprintf(stderr, "Invalid port: %s\n", optarg);
          return 1;
        }
        // END: validate server port
        break;
      case 1:
        tnum = atoi(optarg);
        // BEGIN: validate thread count
        // A non-positive thread count would create no useful work or fail.
        if (tnum <= 0) {
          fprintf(stderr, "Invalid thread count: %s\n", optarg);
          return 1;
        }
        // END: validate thread count
        break;
      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Unknown argument\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (port == -1 || tnum == -1) {
    fprintf(stderr, "Using: %s --port 20001 --tnum 4\n", argv[0]);
    return 1;
  }

  int server_fd = socket(AF_INET, SOCK_STREAM, 0);
  if (server_fd < 0) {
    fprintf(stderr, "Can not create server socket!");
    return 1;
  }

  struct sockaddr_in server;
  server.sin_family = AF_INET;
  server.sin_port = htons((uint16_t)port);
  server.sin_addr.s_addr = htonl(INADDR_ANY);

  int opt_val = 1;
  setsockopt(server_fd, SOL_SOCKET, SO_REUSEADDR, &opt_val, sizeof(opt_val));

  int err = bind(server_fd, (struct sockaddr *)&server, sizeof(server));
  if (err < 0) {
    fprintf(stderr, "Can not bind to socket!");
    return 1;
  }

  err = listen(server_fd, 128);
  if (err < 0) {
    fprintf(stderr, "Could not listen on socket\n");
    return 1;
  }

  printf("Server listening at %d\n", port);

  while (true) {
    struct sockaddr_in client;
    socklen_t client_len = sizeof(client);
    int client_fd = accept(server_fd, (struct sockaddr *)&client, &client_len);

    if (client_fd < 0) {
      fprintf(stderr, "Could not establish new connection\n");
      continue;
    }

    while (true) {
      unsigned int buffer_size = sizeof(uint64_t) * 3;
      char from_client[buffer_size];
      ssize_t read = recv(client_fd, from_client, buffer_size, MSG_PEEK);
      if (read == 0)
        break;
      if (read < 0) {
        fprintf(stderr, "Client read failed\n");
        break;
      }
      if (!ReceiveAll(client_fd, from_client, buffer_size)) {
        fprintf(stderr, "Client send wrong or incomplete data format\n");
        break;
      }

      pthread_t threads[tnum];

      uint64_t begin = 0;
      uint64_t end = 0;
      uint64_t mod = 0;
      memcpy(&begin, from_client, sizeof(uint64_t));
      memcpy(&end, from_client + sizeof(uint64_t), sizeof(uint64_t));
      memcpy(&mod, from_client + 2 * sizeof(uint64_t), sizeof(uint64_t));

      fprintf(stdout, "Receive: %llu %llu %llu\n",
              (unsigned long long)begin, (unsigned long long)end,
              (unsigned long long)mod);

      struct FactorialArgs args[tnum];
      for (int i = 0; i < tnum; i++) {
        // BEGIN: split range between server threads
        // Each thread receives a non-overlapping interval of [begin,end].
        uint64_t count = end >= begin ? end - begin + 1 : 0;
        uint64_t chunk = count / (uint64_t)tnum;
        uint64_t remainder = count % (uint64_t)tnum;
        uint64_t thread_begin;
        uint64_t thread_end;

        if (count == 0) {
          thread_begin = 1;
          thread_end = 0;
        } else {
          uint64_t start_offset = (uint64_t)i * chunk +
                                  ((uint64_t)i < remainder ? (uint64_t)i
                                                           : remainder);
          uint64_t thread_count =
              chunk + ((uint64_t)i < remainder ? 1 : 0);
          thread_begin = begin + start_offset;
          thread_end =
              thread_count == 0 ? thread_begin - 1
                                : thread_begin + thread_count - 1;
        }

        args[i].begin = thread_begin;
        args[i].end = thread_end;
        args[i].mod = mod;
        args[i].result = 1;
        // END: split range between server threads

        if (pthread_create(&threads[i], NULL, ThreadFactorial,
                           (void *)&args[i])) {
          printf("Error: pthread_create failed!\n");
          return 1;
        }
      }

      uint64_t total = 1;
      for (int i = 0; i < tnum; i++) {
        pthread_join(threads[i], NULL);
        total = MultModulo(total, args[i].result, mod);
      }

      printf("Total: %llu\n", (unsigned long long)total);

      char buffer[sizeof(total)];
      memcpy(buffer, &total, sizeof(total));
      if (!SendAll(client_fd, buffer, sizeof(total))) {
        fprintf(stderr, "Can't send data to client\n");
        break;
      }
    }

    shutdown(client_fd, SHUT_RDWR);
    close(client_fd);
  }

  return 0;
}
