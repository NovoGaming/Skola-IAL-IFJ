#include "../../logger.h"
int main(int argc, char **argv) {
  DEBUG_ERR("Not good!");
  DEBUG_WARN("Warning!");
  DEBUG_INFO("2+2 = %i", 4);
  print_error("error print!");
  print_warn("warn print!");
  print_info("info print!");

  set_verbosity(verbosity_errors);
  print_error("Error print at verbosity %i. Should print!", 1);
  print_warn("Warn print at verbosity 2. Should NOT print!");
  print_info("Info print at verbosity 3. Should NOT print!");
  print_message(99, "Invalid message to check that it does fail,2+2 = %i\r\n",
                4);
  return 0;
}
