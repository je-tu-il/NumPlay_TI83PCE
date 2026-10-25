#ifndef EPSILON_APP_H
#define EPSILON_APP_H
#include <stdint.h>
#include <stdbool.h>
#include <stddef.h>

static inline void np_app_begin(void) {}
static inline int np_app_end(void) { return 0; }
static inline bool epsilon_slow_model(void) { return false; }
#endif
