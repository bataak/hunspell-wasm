#include <emscripten.h>
#include <math.h>
#include <time.h>

extern "C" clock_t clock(void) {
  return (clock_t)fmod(emscripten_get_now() * (CLOCKS_PER_SEC / 1000.0),
                       1073741824.0);
}
