#include "save.h"
#include <string.h>
#include "np.h"

Progress progress;

void save_load(void) {
  memset(&progress, 0, sizeof progress);
  uint32_t len = 0;
  const uint8_t *d = np_file_read("drivemad.sav", &len);
  if (d && len >= sizeof progress) {
    memcpy(&progress, d, sizeof progress);
  }
}

void save_store(void) {
  np_file_write("drivemad.sav", &progress, sizeof progress);
}
