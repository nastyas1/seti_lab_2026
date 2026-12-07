#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>

#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <pthread.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "factorial_mod.h"

#ifndef UINT64_MAX
#define UINT64_MAX ((uint64_t)-1)
#endif

struct Server {
  char ip[255];
  int port;
};

struct ServerTask {
  struct Server server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
  int error;
};

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  char *end = NULL;
  errno = 0;
  unsigned long long i = strtoull(str, &end, 10);
  if (errno == ERANGE || *str == '\0' || *end != '\0') {
    fprintf(stderr, "Invalid uint64_t value: %s\n", str);
    return false;
  }

  *val = i;
  return true;
}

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

// BEGIN: worker for parallel client-server connections
// It isolates each connection, which lets all servers run at the same time.
static void *RunServerTask(void *argument) {
  struct ServerTask *task = (struct ServerTask *)argument;
  task->result = 1;
  task->error = 0;

  char port_string[32];
  snprintf(port_string, sizeof(port_string), "%d", task->server.port);

  struct addrinfo hints;
  struct addrinfo *address = NULL;
  memset(&hints, 0, sizeof(hints));
  hints.ai_family = AF_INET;
  hints.ai_socktype = SOCK_STREAM;

  if (getaddrinfo(task->server.ip, port_string, &hints, &address) != 0) {
    task->error = 1;
    return NULL;
  }

  int socket_fd = socket(address->ai_family, address->ai_socktype,
                         address->ai_protocol);
  if (socket_fd < 0) {
    freeaddrinfo(address);
    task->error = 1;
    return NULL;
  }

  if (connect(socket_fd, address->ai_addr, address->ai_addrlen) < 0) {
    fprintf(stderr, "Connection failed to %s:%d\n", task->server.ip,
            task->server.port);
    close(socket_fd);
    freeaddrinfo(address);
    task->error = 1;
    return NULL;
  }
  freeaddrinfo(address);

  char request[sizeof(uint64_t) * 3];
  memcpy(request, &task->begin, sizeof(uint64_t));
  memcpy(request + sizeof(uint64_t), &task->end, sizeof(uint64_t));
  memcpy(request + 2 * sizeof(uint64_t), &task->mod, sizeof(uint64_t));

  if (!SendAll(socket_fd, request, sizeof(request))) {
    task->error = 1;
    close(socket_fd);
    return NULL;
  }

  char response[sizeof(uint64_t)];
  if (!ReceiveAll(socket_fd, response, sizeof(response))) {
    task->error = 1;
    close(socket_fd);
    return NULL;
  }

  memcpy(&task->result, response, sizeof(task->result));
  close(socket_fd);
  return NULL;
}
// END: worker for parallel client-server connections

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  bool k_set = false;
  bool mod_set = false;
  char servers[255] = {'\0'};

  while (true) {
    static struct option options[] = {{"k", required_argument, 0, 0},
                                      {"mod", required_argument, 0, 0},
                                      {"servers", required_argument, 0, 0},
                                      {0, 0, 0, 0}};

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        // BEGIN: parse k argument
        // k and the conversion status are stored separately because k=0 is valid.
        if (!ConvertStringToUI64(optarg, &k))
          return 1;
        k_set = true;
        // END: parse k argument
        break;
      case 1:
        // BEGIN: parse modulo argument
        // Modulo must be positive because remainder division by zero is invalid.
        if (!ConvertStringToUI64(optarg, &mod))
          return 1;
        if (mod == 0) {
          fprintf(stderr, "Modulo must be greater than zero\n");
          return 1;
        }
        mod_set = true;
        // END: parse modulo argument
        break;
      case 2:
        // BEGIN: store server list path
        // The fixed-size buffer follows the original interface and prevents overflow.
        if (strlen(optarg) >= sizeof(servers)) {
          fprintf(stderr, "Server file path is too long\n");
          return 1;
        }
        memcpy(servers, optarg, strlen(optarg) + 1);
        // END: store server list path
        break;
      default:
        printf("Index %d is out of options\n", option_index);
      }
    } break;

    case '?':
      printf("Arguments error\n");
      break;
    default:
      fprintf(stderr, "getopt returned character code 0%o?\n", c);
    }
  }

  if (!k_set || !mod_set || !strlen(servers)) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }

  // BEGIN: load server list from file
  // Only explicit entries in the file are used, with no hidden default server.
  FILE *servers_file = fopen(servers, "r");
  if (servers_file == NULL) {
    fprintf(stderr, "Can not open server file: %s\n", servers);
    return 1;
  }

  unsigned int servers_num = 0;
  struct Server *to = NULL;
  char line[512];
  while (fgets(line, sizeof(line), servers_file) != NULL) {
    char *start = line;
    while (*start == ' ' || *start == '\t')
      start++;
    char *comment = strchr(start, '#');
    if (comment != NULL)
      *comment = '\0';
    start[strcspn(start, "\r\n")] = '\0';

    char *colon = strrchr(start, ':');
    if (*start == '\0' || colon == NULL || colon == start ||
        colon[1] == '\0')
      continue;

    *colon = '\0';
    char *port_text = colon + 1;
    errno = 0;
    char *port_end = NULL;
    unsigned long port = strtoul(port_text, &port_end, 10);
    if (errno != 0 || *port_end != '\0' || port == 0 || port > 65535) {
      fprintf(stderr, "Invalid server entry: %s\n", line);
      fclose(servers_file);
      free(to);
      return 1;
    }

    size_t ip_length = strlen(start);
    if (ip_length >= sizeof(((struct Server *)0)->ip)) {
      fprintf(stderr, "Server IP is too long: %s\n", start);
      fclose(servers_file);
      free(to);
      return 1;
    }

    struct Server *resized =
        realloc(to, sizeof(struct Server) * (servers_num + 1));
    if (resized == NULL) {
      fprintf(stderr, "Can not allocate server list\n");
      fclose(servers_file);
      free(to);
      return 1;
    }
    to = resized;
    memcpy(to[servers_num].ip, start, ip_length + 1);
    to[servers_num].port = (int)port;
    servers_num++;
  }
  fclose(servers_file);

  if (servers_num == 0) {
    fprintf(stderr, "Server file contains no valid servers\n");
    free(to);
    return 1;
  }
  // END: load server list from file

  // BEGIN: split work and run servers in parallel
  // Each server receives one disjoint interval; one pthread per server
  // prevents waiting for each connection sequentially.
  struct ServerTask *tasks =
      calloc(servers_num, sizeof(struct ServerTask));
  pthread_t *threads = malloc(sizeof(pthread_t) * servers_num);
  if (tasks == NULL || threads == NULL) {
    fprintf(stderr, "Can not allocate server tasks\n");
    free(tasks);
    free(threads);
    free(to);
    return 1;
  }

  uint64_t chunk = k / servers_num;
  uint64_t remainder = k % servers_num;
  uint64_t base = 0;
  for (unsigned int i = 0; i < servers_num; i++) {
    uint64_t task_size =
        chunk + (i < remainder ? 1 : 0);
    tasks[i].server = to[i];
    tasks[i].begin = k == 0 ? 1 : base + 1;
    tasks[i].end = k == 0 ? 0 : base + task_size;
    tasks[i].mod = mod;
    tasks[i].result = 1;
    tasks[i].error = 0;
    base = tasks[i].end;

    if (pthread_create(&threads[i], NULL, RunServerTask, &tasks[i]) != 0) {
      fprintf(stderr, "Error: pthread_create failed\n");
      free(tasks);
      free(threads);
      free(to);
      return 1;
    }
  }

  uint64_t answer = 1;
  for (unsigned int i = 0; i < servers_num; i++) {
    pthread_join(threads[i], NULL);
    if (tasks[i].error) {
      fprintf(stderr, "Server task failed: %s:%d\n", tasks[i].server.ip,
              tasks[i].server.port);
      free(tasks);
      free(threads);
      free(to);
      return 1;
    }
    answer = MultModulo(answer, tasks[i].result, mod);
  }
  // END: split work and run servers in parallel

  printf("answer: %llu\n", (unsigned long long)answer);
  free(tasks);
  free(threads);
  free(to);

  return 0;
}
