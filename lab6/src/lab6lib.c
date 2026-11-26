#include "lab6lib.h"
#include <errno.h>
#include <inttypes.h>
#include <stdlib.h>
#include <sys/socket.h>

uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod) {
  return (uint64_t)((__uint128_t)a * b % mod);
}

bool ConvertStringToUI64(const char *str, uint64_t *val) {
  if (str == NULL || *str == '\0')
    return false;

  for (const char *p = str; *p != '\0'; p++) {
    if (*p < '0' || *p > '9')
      return false;
  }

  errno = 0;
  char *end = NULL;
  uintmax_t number = strtoumax(str, &end, 10);

  if (errno != 0 || *end != '\0' || number > UINT64_MAX)
    return false;

  *val = (uint64_t)number;
  return true;
}

bool SendAll(int fd, const void *buffer, size_t size) {
  const char *data = buffer;
  size_t sent = 0;

  while (sent < size) {
    ssize_t result = send(fd, data + sent, size - sent, MSG_NOSIGNAL);

    if (result < 0 && errno == EINTR)
      continue;

    if (result <= 0)
      return false;

    sent += (size_t)result;
  }

  return true;
}

bool RecvAll(int fd, void *buffer, size_t size) {
  char *data = buffer;
  size_t received = 0;

  while (received < size) {
    ssize_t result = recv(fd, data + received, size - received, 0);

    if (result < 0 && errno == EINTR)
      continue;

    if (result <= 0)
      return false;

    received += (size_t)result;
  }

  return true;
}