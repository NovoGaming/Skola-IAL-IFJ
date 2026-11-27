/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Michal holoubek (x247006)
 */

#include "../Src/Logger/logger.h"
int main(int argc, char **argv) {
  DEBUG_ERR("Not good!");
  DEBUG_WARN("Warning!");
  DEBUG_INFO("2+2 = %i", 4);

  set_verbosity(verbosity_errors);
  print_message(1, 0, "Error print at verbosity %i. Should print!\r\n", 0);
  print_message(2, 1, "Warn print at verbosity 1. Should NOT print!\r\n");
  print_message(3, 2, "Info print at verbosity 2. Should NOT print!\r\n");
  print_message(99, 99,
                "Invalid message to check that it does fail,2+2 = %i\r\n", 4);
  return 0;
}
