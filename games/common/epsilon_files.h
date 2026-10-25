#ifndef EPSILON_FILES_H
#define EPSILON_FILES_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

#ifdef __cplusplus
extern "C" {
#endif

const uint8_t *ef_read(const char *name, uint32_t *len);
bool ef_write(const char *name, const void *data, uint32_t len);

#ifdef __cplusplus
}
#endif

#endif
