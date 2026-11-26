#include <limits.h>
#include <stdbool.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <stdint.h>
#include <inttypes.h>
#include <errno.h>
#include "lab6lib.h"

#include <getopt.h>
#include <netinet/in.h>
#include <netinet/ip.h>
#include <sys/socket.h>
#include <sys/types.h>

#include "pthread.h"

struct FactorialArgs {
  uint64_t begin;
  uint64_t end;
  uint64_t mod;
  uint64_t result;
};

uint64_t Factorial(const struct FactorialArgs *args) {
  uint64_t ans = 1 % args->mod;

  if (args->begin > args->end)
    return ans;

  for (uint64_t i = args->begin; ; i++) {
    ans = MultModulo(ans, i, args->mod);

    if (i == args->end || ans == 0)
      break;
  }

  return ans;
}

void *ThreadFactorial(void *args) {
  struct FactorialArgs *fargs = args;
  fargs->result = Factorial(fargs);
  return NULL;
}

int main(int argc, char **argv) {
  int tnum = -1;
  int port = -1;

  while (true) {
    static struct option options[] = {
        {"port", required_argument, 0, 0},
        {"tnum", required_argument, 0, 0},
        {0, 0, 0, 0}
    };

    int option_index = 0;
    int c = getopt_long(argc, argv, "", options, &option_index);

    if (c == -1)
      break;

    switch (c) {
    case 0: {
      switch (option_index) {
      case 0: {
        uint64_t value;

        if (!ConvertStringToUI64(optarg, &value) ||
            value == 0 || value > 65535) {
          fprintf(stderr, "Port must be from 1 to 65535\n");
          return 1;
        }

        port = (int)value;
        break;
      }

      case 1: {
        uint64_t value;

        if (!ConvertStringToUI64(optarg, &value) ||
            value == 0 || value > 256) {
          fprintf(stderr, "tnum must be from 1 to 256\n");
          return 1;
        }

        tnum = (int)value;
        break;
      }

      default:
        fprintf(stderr, "Unknown option\n");
        return 1;
      }
      break;
    }

    case '?':
      fprintf(stderr, "Unknown argument\n");
      return 1;

    default:
      fprintf(stderr, "Arguments error\n");
      return 1;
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

  fflush(stdout);

while (true) {
  struct sockaddr_in client;
  socklen_t client_len = sizeof(client);

  int client_fd = accept(server_fd,
                         (struct sockaddr *)&client,
                         &client_len);

  if (client_fd < 0) {
    if (errno == EINTR)
      continue;

    perror("accept");
    break;
  }

  while (true) {
    uint64_t task[3];

    if (!RecvAll(client_fd, task, sizeof(task)))
      break;

    uint64_t begin = task[0];
    uint64_t end = task[1];
    uint64_t mod = task[2];

    if (begin == 0 || end < begin || mod == 0) {
      fprintf(stderr, "Invalid task\n");
      break;
    }

    printf("Receive: begin=%" PRIu64 ", end=%" PRIu64
           ", mod=%" PRIu64 "\n", begin, end, mod);

    uint64_t length = end - begin + 1;
    int workers = tnum;

    if (length < (uint64_t)workers)
      workers = (int)length;

    pthread_t threads[256];
    struct FactorialArgs args[256] = {0};

    uint64_t next_begin = begin;
    int started = 0;

    for (int i = 0; i < workers; i++) {
      uint64_t part_size = length / (uint64_t)workers;

      if ((uint64_t)i < length % (uint64_t)workers)
        part_size++;

      args[i].begin = next_begin;
      args[i].end = next_begin + (part_size - 1);
      args[i].mod = mod;

      int error = pthread_create(&threads[i], NULL,
                                 ThreadFactorial, &args[i]);

      if (error != 0) {
        fprintf(stderr, "pthread_create: %s\n", strerror(error));
        break;
      }

      started++;

      if (i + 1 < workers)
        next_begin = args[i].end + 1;
    }

    for (int i = 0; i < started; i++) {
      int error = pthread_join(threads[i], NULL);

      if (error != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(error));
        exit(1);
      }
    }

    if (started != workers) {
      fprintf(stderr, "Calculation failed\n");
      break;
    }

    uint64_t total = 1 % mod;

    for (int i = 0; i < workers; i++)
      total = MultModulo(total, args[i].result, mod);

    if (!SendAll(client_fd, &total, sizeof(total))) {
      fprintf(stderr, "Cannot send result\n");
      break;
    }

    printf("Total: %" PRIu64 "\n", total);
    fflush(stdout);
  }

  shutdown(client_fd, SHUT_RDWR);
  close(client_fd);
}

  close(server_fd);

  return 0;
}
