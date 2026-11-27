/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Michal holoubek (x247006)
 */

#include "logger.h"
#include <stdlib.h>

// Chybovy kod, 0 = nic
int error_code = 0;

// Vychozi uroven tisku
#ifdef DEFAULT_VERBOSITY
// Pouzij kompilacni parametr
int verbosity_level = DEFAULT_VERBOSITY;
#else
// Nezadano behem kompilace, pouzij "warnings"
int verbosity_level = verbosity_warnings;
#endif

// Nastav uroven vypisu zprav.
// Zprava se vytiskne, pokud jeji uroven je kritictejsi ( = nizsi/rovna) nez
// uroven vypisu
void set_verbosity(int verbosity) { verbosity_level = verbosity; }

// Tabulka na prevod typ -> zpravu
const char *message_type[] = {IN_RED("ERROR"), IN_YELLOW("WARN "),
                              IN_BLUE("INFO ")};
#define N_MESSAGE_TYPES (sizeof(message_type) / sizeof(*message_type))

// Genericka metoda pro tisk zprav.
//   Zkontroluje uroven vypisu a pripande vytiskne zpravu
#ifdef IMMEDIATE_ABORT
__attribute__((noreturn)) void print_message(int retcode, int level,
                                             const char *format, ...) {
#else
void print_message(int retcode, int level, const char *format, ...) {
#endif
  // setup argv
  va_list vfp_args;
  va_start(vfp_args, format);
  // Pokud nedoslo k drivejsi chybe, nastav chybovy kod
  if (error_code == 0)
    error_code = retcode;

  // Zkontroluj zda je zprava v rozumnem rozmezi
  // tzn. mezi 0 a poctu typu ( = velikost pole message_types)
  if (level >= 0 && level < N_MESSAGE_TYPES) {
    // Pokud tisteni zpravy povoleno, vytiskni
    if (level <= verbosity_level) {
      fputs(message_type[level], stderr); // zacni kritickosti
      vfprintf(stderr, format, vfp_args); // pokracuj formatem
    }
#ifdef IMMEDIATE_ABORT
    exit(retcode);
#endif
    // vycisti argv
    va_end(vfp_args);
  } else {
    // Sanity check selhal: neznamy typ.
    // Vytiskni meta-chybu abychom ji nasli co nejdriv.
    DEBUG_ERROR(
        "Invalid logging level %i on the following format string: \"%s\"\r\n",
        level, format);
    va_end(vfp_args);
#ifdef IMMEDIATE_ABORT
    exit(99);
#endif
  }
}

int check_errors() { return error_code; }
