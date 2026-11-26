#include <netinet/in.h>
#include <stdio.h>
#include <stdlib.h>

#include <arpa/inet.h>
#include <string.h>
#include <sys/socket.h>
#include <sys/stat.h>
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
  int sockfd, n;
  char sendline[bufsize], recvline[bufsize + 1];
  struct sockaddr_in servaddr;

  memset(&servaddr, 0, sizeof(servaddr));
  servaddr.sin_family = AF_INET;
  servaddr.sin_port = htons(port);

  if (inet_pton(AF_INET, argv[1], &servaddr.sin_addr) != 1) {
    fprintf(stderr, "Invalid IP address\n");
    exit(1);
  }
  if ((sockfd = socket(AF_INET, SOCK_DGRAM, 0)) < 0) {
    perror("socket problem");
    exit(1);
  }

  printf("Enter string\n");

  while ((n = read(0, sendline, bufsize)) > 0) {
    if (sendto(sockfd, sendline, n, 0, (struct sockaddr *)&servaddr, sizeof(struct sockaddr_in)) == -1) {
      perror("sendto problem");
      exit(1);
    }

    int received = recvfrom(sockfd, recvline, bufsize, 0, NULL, NULL);

    if (received == -1) {
      perror("recvfrom problem");
      exit(1);
    }

    recvline[received] = '\0';

    printf("REPLY FROM SERVER= %s\n", recvline);
  }
  close(sockfd);
}
