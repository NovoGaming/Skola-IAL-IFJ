//TODO add common file header


#include <stdio.h>
#include <stdarg.h>

////////////////////////////////////////////////////////////////////////////////
// Nastaveni barev
// TODO: Rozhodnout zda chceme pouzit COLORLESS env var

#ifdef GRAYSCALE

//Pokud barvy vypnute, obal zavorkami
#define IN_RED(msg)    "[" msg "]"
#define IN_GREEN(msg)  "[" msg "]"
#define IN_YELLOW(msg) "[" msg "]"
#define IN_BLUE(msg)   "[" msg "]"

#else

//Pokud zapnute, obal ANSI escape kody na barvu / reset barev
#define IN_RED(msg) "\033[31m[" msg "]\033[m"
#define IN_GREEN(msg) "\033[32m[" msg "]\033[m"
#define IN_YELLOW(msg) "\033[33m[" msg "]\033[m"
#define IN_BLUE(msg) "\033[94m[" msg "]\033[m"

#endif

////////////////////////////////////////////////////////////////////////////////
//Makra na debugovaci zpravy: vyzaduji -DDEBUG
#ifdef DEBUG

//Genericky vzor.
#define DEBUG_GENERIC(msg,format,...) \
	fprintf(stderr, msg format __VA_OPT__(,) __VA_ARGS__)


//Definice maker pro debug zpravy ERR/WARN/INF.
//Imituje fprintf(stderr,format,...) vcetne formatu.
#define	DEBUG_INFO(format,...) \
	DEBUG_GENERIC(IN_BLUE("INFO "), format "\r\n" __VA_OPT__(,) __VA_ARGS__)
#define	DEBUG_WARN(format,...) \
	DEBUG_GENERIC(IN_YELLOW("WARN "), format "\r\n" __VA_OPT__(,) __VA_ARGS__) 
#define	DEBUG_ERR(format,...) \
	DEBUG_GENERIC(IN_RED("ERROR"), format "\r\n" __VA_OPT__(,) __VA_ARGS__) 
#else

//Vypnute - zahod makro
#define	DEBUG_INFO(...)
#define	DEBUG_WARN(...)
#define	DEBUG_ERR(...)

#endif //DEBUG


////////////////////////////////////////////////////////////////////////////////
// - Rizeni mnozstvi vystupu

//-1 - Bez tisku chyb
//0 - Chyby
//1 - Chyby, varovani
//2 - Chyby, varovani, zpravy.
enum {
	verbosity_muted = -1,
	verbosity_errors = 0,
	verbosity_warnings = 1,
	verbosity_info = 2
};


//Nastavi podrobnost vystupu na danou uroven v danych limitech.
void set_verbosity(int verbosity);


//Genericka metoda pro tisk zprav.
//  Zkontroluje uroven vypisu a pripande vytiskne zpravu
//  Typ zpravy se prida na zacatek
//
//  int level: uroven vypisu zpravy.
//  char* format: fprintf format zpravy.
//  ...: argumenty pro fprintf
//TODO: pridat varovani printf vararg
void print_message(int level,char* format,...);


//Specificke chybove hlasky:
//print_error_lexer(format,...)		Chyba lexeru
//print_error_syntax(format,...)	Chyba syntaxe
//print_error_semantics(format,...)	Chyba semantiky
//print_error_others(format,...)	Jina Chyba
#define print_error_lexer(format,...) \
	print_message(verbosity_errors,"Chyba lexikalni analyzy: " format "\r\n" __VA_OPT__(,) __VA_ARGS__)
#define print_error_syntax(format,...) \
	print_message(verbosity_errors,"Chyba syntaxe: " format "\r\n" __VA_OPT__(,) __VA_ARGS__)
#define print_error_semantics(format,...) \
	print_message(verbosity_errors,"Chyba semantiky: " format "\r\n" __VA_OPT__(,) __VA_ARGS__)
#define print_error_others(format,...) \
	print_message(verbosity_errors,"Chyba : ",format "\r\n" __VA_OPT__(,) __VA_ARGS__)


//aliasy
#define DEBUG_ERROR(...) DEBUG_ERR(__VA_ARGS__)

