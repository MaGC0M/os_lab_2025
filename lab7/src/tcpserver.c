#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>
#include <errno.h>

int ReadNumber(const char *text, int maximum) {
  errno = 0;
  char *end = NULL;
  long value = strtol(text, &end, 10);

  if (text[0] == '\0' || *end != '\0' ||
      errno != 0 || value < 1 || value > maximum) {
    fprintf(stderr, "Invalid number: %s. Allowed: 1..%d\n",
            text, maximum);
    exit(1);
  }

  return (int)value;
}

int main(int argc, char *argv[]) {
  if (argc != 3) {
    fprintf(stderr, "Usage: %s PORT BUFSIZE\n", argv[0]);
    return 1;
  }

  int port = ReadNumber(argv[1], 65535);
  int bufsize = ReadNumber(argv[2], 65507);
  const size_t kSize = sizeof(struct sockaddr_in);

  int lfd, cfd;
  int nread;
  char buf[bufsize];
  struct sockaddr_in servaddr;
  struct sockaddr_in cliaddr;

  if ((lfd = socket(AF_INET, SOCK_STREAM, 0)) < 0) {
    perror("socket");
    exit(1);
  }

  memset(&servaddr, 0, kSize);
  servaddr.sin_family = AF_INET;
  servaddr.sin_addr.s_addr = htonl(INADDR_ANY);
  servaddr.sin_port = htons(port);

  if (bind(lfd, (	struct sockaddr *)&servaddr, kSize) < 0) {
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

    while ((nread = read(cfd, buf, bufsize)) > 0) {
      if (write(1, buf, nread) < 0) {
        perror("write");
        exit(1);
      }
    }

    if (nread == -1) {
      perror("read");
      exit(1);
    }
    close(cfd);
  }
}
