#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <inttypes.h>
#include <pthread.h>
#include <arpa/inet.h>
#include "lab6lib.h"

#include <errno.h>
#include <getopt.h>
#include <netdb.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

struct Server {
  char ip[255];
  int port;
};

struct ClientThreadArgs {
  struct Server *server;
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
  bool success;
};

void *WorkWithServer(void *argument) {
  struct ClientThreadArgs *args = argument;
  args->success = false;

  struct sockaddr_in address = {0};
  address.sin_family = AF_INET;
  address.sin_port = htons((uint16_t)args->server->port);

  if (inet_pton(AF_INET, args->server->ip, &address.sin_addr) != 1) {
    fprintf(stderr, "Invalid IP: %s\n", args->server->ip);
    return NULL;
  }

  int sck = socket(AF_INET, SOCK_STREAM, 0);
  if (sck < 0) {
    perror("socket");
    return NULL;
  }

  if (connect(sck, (struct sockaddr *)&address, sizeof(address)) < 0) {
    fprintf(stderr, "Cannot connect to %s:%d: %s\n",
            args->server->ip, args->server->port, strerror(errno));
    close(sck);
    return NULL;
  }

  uint64_t task[3] = {
      args->begin,
      args->end,
      args->mod
  };

  if (!SendAll(sck, task, sizeof(task))) {
    fprintf(stderr, "Cannot send task to %s:%d\n",
            args->server->ip, args->server->port);
    close(sck);
    return NULL;
  }

  if (!RecvAll(sck, &args->result, sizeof(args->result))) {
    fprintf(stderr, "Cannot receive result from %s:%d\n",
            args->server->ip, args->server->port);
    close(sck);
    return NULL;
  }

  args->success = true;
  close(sck);
  return NULL;
}

int main(int argc, char **argv) {
  uint64_t k = 0;
  uint64_t mod = 0;
  bool k_set = false;
  bool mod_set = false;
  char servers[255] = {'\0'};

  while (true) {
    static struct option options[] = {
        {"k", required_argument, 0, 0},
        {"mod", required_argument, 0, 0},
        {"servers", required_argument, 0, 0},
        {0, 0, 0, 0}
    };

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0:
        if (!ConvertStringToUI64(optarg, &k)) {
          fprintf(stderr, "Invalid k\n");
          return 1;
        }
        k_set = true;
        break;
      case 1:
        if (!ConvertStringToUI64(optarg, &mod) || mod == 0) {
          fprintf(stderr, "mod must be greater than zero\n");
          return 1;
        }
        mod_set = true;
        break;
      case 2:
        if (strlen(optarg) >= sizeof(servers)) {
          fprintf(stderr, "Servers filename is too long\n");
          return 1;
        }
        strcpy(servers, optarg);
        break;
      default:
        fprintf(stderr, "Unknown option\n");
        return 1;
      }
      break;
    }

    case '?':
      fprintf(stderr, "Arguments error\n");
      return 1;

    default:
      fprintf(stderr, "Arguments error\n");
      return 1;
    }
  }

  if (!k_set || !mod_set || servers[0] == '\0' || optind != argc) {
    fprintf(stderr, "Using: %s --k 1000 --mod 5 --servers /path/to/file\n",
            argv[0]);
    return 1;
  }

  FILE *file = fopen(servers, "r");
  if (file == NULL) {
    perror("Cannot open servers file");
    return 1;
  }

  struct Server *to = NULL;
  size_t servers_num = 0;
  char line[512];

  while (fgets(line, sizeof(line), file) != NULL) {
    char ip[255];
    char port_text[32];
    char extra;
    uint64_t port_value;

    int fields = sscanf(line, " %254[^:]:%31s %c",
                        ip, port_text, &extra);

    if (fields == EOF)
      continue;

    struct in_addr address;

    if (fields != 2 ||
        !ConvertStringToUI64(port_text, &port_value) ||
        port_value == 0 || port_value > 65535 ||
        inet_pton(AF_INET, ip, &address) != 1 ||
        servers_num >= 256) {
      fprintf(stderr, "Invalid servers file line: %s", line);
      fclose(file);
      free(to);
      return 1;
    }

    struct Server *new_to =
        realloc(to, (servers_num + 1) * sizeof(*to));

    if (new_to == NULL) {
      perror("realloc");
      fclose(file);
      free(to);
      return 1;
    }

    to = new_to;
    strcpy(to[servers_num].ip, ip);
    to[servers_num].port = (int)port_value;
    servers_num++;
  }

  if (ferror(file)) {
    fprintf(stderr, "Cannot read servers file\n");
    fclose(file);
    free(to);
    return 1;
  }

  fclose(file);

  if (servers_num == 0) {
    fprintf(stderr, "Servers file is empty\n");
    free(to);
    return 1;
  }

  if (k == 0) {
    printf("answer: %" PRIu64 "\n", (uint64_t)(1 % mod));
    free(to);
    return 0;
  }

  size_t active_servers = servers_num;

  if (k < active_servers)
    active_servers = (size_t)k;

  pthread_t threads[256];
  struct ClientThreadArgs args[256] = {0};

  uint64_t next_begin = 1;
  size_t started = 0;

  for (size_t i = 0; i < active_servers; i++) {
    uint64_t part_size = k / active_servers;

    if (i < k % active_servers)
      part_size++;

    args[i].server = &to[i];
    args[i].begin = next_begin;
    args[i].end = next_begin + (part_size - 1);
    args[i].mod = mod;

    int error = pthread_create(&threads[i], NULL,
                              WorkWithServer, &args[i]);

    if (error != 0) {
      fprintf(stderr, "pthread_create: %s\n", strerror(error));
      break;
    }

    started++;

    if (i + 1 < active_servers)
      next_begin = args[i].end + 1;
  }

  bool success = started == active_servers;

  for (size_t i = 0; i < started; i++) {
    int error = pthread_join(threads[i], NULL);

    if (error != 0) {
      fprintf(stderr, "pthread_join: %s\n", strerror(error));
      exit(1);
    }

    if (!args[i].success)
      success = false;
  }

  if (!success) {
    fprintf(stderr, "Calculation failed\n");
    free(to);
    return 1;
  }

  uint64_t answer = 1 % mod;

  for (size_t i = 0; i < active_servers; i++) {
    printf("%s:%d: [%" PRIu64 ", %" PRIu64 "] -> %" PRIu64 "\n",
          to[i].ip, to[i].port,
          args[i].begin, args[i].end, args[i].result);

    answer = MultModulo(answer, args[i].result, mod);
  }

  printf("answer: %" PRIu64 "\n", answer);

  free(to);

  return 0;
}
