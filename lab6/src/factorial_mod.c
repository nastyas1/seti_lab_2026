#include "factorial_mod.h"

// BEGIN: shared modulo multiplication implementation
// Binary decomposition avoids overflow in (a + b) and (a * 2).
uint64_t MultModulo(uint64_t a, uint64_t b, uint64_t mod) {
  if (mod == 0)
    return 0;

  uint64_t result = 0;
  a %= mod;
  b %= mod;

  while (b > 0) {
    if (b & 1U) {
      result = result >= mod - a ? result - (mod - a)
                                 : result + a;
    }
    a = a >= mod - a ? a - (mod - a) : a + a;
    b >>= 1U;
  }
  return result;
}
// END: shared modulo multiplication implementation
