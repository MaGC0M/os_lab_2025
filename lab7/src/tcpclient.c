#include <arpa/inet.h>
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
    if (argc != 4) {
    fprintf(stderr, "Usage: %s IP PORT BUFSIZE\n", argv[0]);
    return 1;
  }

  int port = ReadNumber(argv[2], 65535);
  int bufsize = ReadNumber(argv[3], 65507);
  int fd;
  int nread;
  char buf[bufsize];
  struct sockaddr_in servaddr;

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

  servaddr.sin_port = htons(port);

  if (connect(fd, (struct sockaddr *)&servaddr, sizeof(servaddr)) < 0) {
    perror("connect");
    exit(1);
  }

  printf("Input message to send\n");
  while ((nread = read(0, buf, bufsize)) > 0) {
    if (write(fd, buf, nread) < 0) {
      perror("write");
      exit(1);
    }
  }

  close(fd);
  exit(0);
}
