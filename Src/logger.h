/*
* Projekt: Překladač jazyka IFJ26 (IFJ/IAL 2026/2027)
 * Autor:   Michal holoubek (x247006)
 */

#include <stdarg.h>
#include <stdio.h>

////////////////////////////////////////////////////////////////////////////////
// Nastaveni barev
// TODO: Rozhodnout zda chceme pouzit COLORLESS env var

#ifdef GRAYSCALE

// Pokud barvy vypnute, obal zavorkami
#define IN_RED(msg) "[" msg "]"
#define IN_GREEN(msg) "[" msg "]"
#define IN_YELLOW(msg) "[" msg "]"
#define IN_BLUE(msg) "[" msg "]"

#else

// Pokud zapnute, obal ANSI escape kody na barvu / reset barev
#define IN_RED(msg) "\033[31m[" msg "]\033[m"
#define IN_GREEN(msg) "\033[32m[" msg "]\033[m"
#define IN_YELLOW(msg) "\033[33m[" msg "]\033[m"
#define IN_BLUE(msg) "\033[94m[" msg "]\033[m"

#endif

////////////////////////////////////////////////////////////////////////////////
// Makra na debugovaci zpravy: vyzaduji -DDEBUG
#ifdef DEBUG

// Genericky vzor.
#define DEBUG_GENERIC(msg, format, ...)                                        \
  fprintf(stderr, msg format __VA_OPT__(, ) __VA_ARGS__)

// Definice maker pro debug zpravy ERR/WARN/INF.
// Imituje fprintf(stderr,format,...) vcetne formatu.
#define DEBUG_INFO(format, ...)                                                \
  DEBUG_GENERIC(IN_BLUE("INFO "), format "\r\n" __VA_OPT__(, ) __VA_ARGS__)
#define DEBUG_WARN(format, ...)                                                \
  DEBUG_GENERIC(IN_YELLOW("WARN "), format "\r\n" __VA_OPT__(, ) __VA_ARGS__)
#define DEBUG_ERR(format, ...)                                                 \
  DEBUG_GENERIC(IN_RED("ERROR"), format "\r\n" __VA_OPT__(, ) __VA_ARGS__)
#else

// Vypnute - zahod makro
#define DEBUG_INFO(...)
#define DEBUG_WARN(...)
#define DEBUG_ERR(...)

#endif // DEBUG

////////////////////////////////////////////////////////////////////////////////
// - Rizeni mnozstvi vystupu

//-1 - Bez tisku chyb
// 0 - Chyby
// 1 - Chyby, varovani
// 2 - Chyby, varovani, zpravy.
enum {
  verbosity_muted = -1,
  verbosity_errors = 0,
  verbosity_warnings = 1,
  verbosity_info = 2
};

// Nastavi podrobnost vystupu na danou uroven v danych limitech.
void set_verbosity(int verbosity);

// Genericka metoda pro tisk zprav.
//   Zkontroluje uroven vypisu a pripande vytiskne zpravu
//   Typ zpravy se prida na zacatek
//
//   int level: uroven vypisu zpravy.
//   char* format: fprintf format zpravy.
//   ...: argumenty pro fprintf
// TODO: pridat varovani printf vararg
#ifdef IMMEDIATE_ABORT
__attribute__((noreturn)) void print_message(int retcode, int level,
                                             const char *format, ...);
#else
void print_message(int retcode, int level, const char *format, ...);
#endif
// Chybove hlasky:

// Formatovane chybove zpravy - berou format + parametry
// Chyba 1 - Lexer
#define error_lexical(format, ...)                                             \
  print_message(1, verbosity_errors,                                           \
                "Chyba lexikalni analyzy: " format "\r\n" __VA_OPT__(, )       \
                    __VA_ARGS__)
// Chyba 2 - Syntakticka chyba
#define error_syntax(format, ...)                                              \
  print_message(2, verbosity_errors,                                           \
                "Chyba syntaxe: " format "\r\n" __VA_OPT__(, ) __VA_ARGS__)
// Chyba 6 - Spatny typ
#define error_type_mismatch(format, ...)                                       \
  print_message(6, verbosity_errors,                                           \
                "Chyba semantiky: chybny typ " format "\r\n" __VA_OPT__(, )    \
                    __VA_ARGS__)
// Chyba 10 - Ostatni semanticke chyby
#define error_other(format, ...)                                               \
  print_message(10, verbosity_errors,                                          \
                "Chyba semantiky:" format "\r\n" __VA_OPT__(, ) __VA_ARGS__)
// Chyba 99 - Chyba kompilatoru
#define error_compilation(format, ...)                                         \
  print_message(99, verbosity_errors,                                          \
                "Chyba kompilatoru: " format "\r\n" __VA_OPT__(, )             \
                    __VA_ARGS__)

// Specificke chyby

// Chyba 3 - chybi definice <ceho> <jmeno>	/ 2 char* parametry: 'ceho' a
// 'jmena'
#define error_missing_symbol(type, name)                                       \
  print_message(3, verbosity_errors,                                           \
                "Chyba semantiky: chybi definice %s '%s'\r\n", type, name)

// Chyba 4 - redefinice <ceho> <jmeno>
#define error_redefined_symbol(type, name)                                     \
  print_message(4, verbosity_errors,                                           \
                "Chyba semantiky: redefinice %s '%s'\r\n", type, name)
// Chyba 5 - Spatny pocet parametru
//	bere parametry 'name', 'need' a 'got'
#define error_param_count_mismatch(name, need, got)                            \
  print_message(5, verbosity_errors,                                           \
                "Chyba semantiky: %s parametru funkce %s: potrebujeme %i, "    \
                "dostali jsme %i\r\n",                                         \
                (need) > (got) ? "Nedostatek" : "Prebytek", name, got, need)
// Chyba 5 - Spatny typ parametru
//	bere jmeno funkce, jmeno parametru, typ v definici, typ pri pouziti
#define error_param_type_mismatch(func, name, need, got)                       \
  print_message(5, verbosity_errors,                                           \
                "Chyba semantiky: Parametr '%s' funkce %s je typu %s, "        \
                "dostali jsme %s\r\n",                                         \
                func, name, need, got)
// Chyba 5 - Spatny parametr pro main
//	bere jmeno funkce, jmeno parametru a typ parametru
#define error_param_in_main(func)                                              \
  print_message(5, verbosity_errors,                                           \
                "Chyba semantiky: Funkce @main '%s' nesmi brat argumenty a "   \
                "musi vracet Unit ",                                           \
                func)
// Chyba 7 - Pokus o prepis nemodifikovatelne promenne
//	bere jmeno promenne
#define error_bad_modify(name)                                                 \
  print_message(7, verbosity_errors,                                           \
                "Chyba semantiky: pokus o modifikaci nemodifikovatelne "       \
                "promenne '%s'\r\n",                                           \
                name)

// Kontrola alokace:
#define assert_alloc(value)                                                    \
  {                                                                            \
    if (value == NULL)                                                         \
      print_message(99, verbosity_errors, "Dosla pamet\r\n");                  \
  }

// aliasy
#define DEBUG_ERROR(...) DEBUG_ERR(__VA_ARGS__)
