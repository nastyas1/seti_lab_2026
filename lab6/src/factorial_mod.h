#ifndef FACTORIAL_MOD_H
#define FACTORIAL_MOD_H

#include <stdint.h>

// BEGIN: shared modulo multiplication API
// Both client and server use this implementation to combine factorial parts.
uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod);
// END: shared modulo multiplication API

#endif
