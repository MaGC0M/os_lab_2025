#ifndef LAB6LIB_H
#define LAB6LIB_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod);
bool ConvertStringToUI64(const char *str, uint64_t *val);
bool SendAll(int fd, const void *buffer, size_t size);
bool RecvAll(int fd, void *buffer, size_t size);

#endif