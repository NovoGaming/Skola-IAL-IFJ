//TODO add common file header




#include <stdio.h>
#include <stdarg.h>

//Moznost vypnuti barev: -DGRAYSCALE vypne tisteni barev.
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
//Imituje fprintf(errno,...) vcetne formatu.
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

//Set verbosity.
//0 - Disable all.
//1 - Errors only.
//2 - Errors, warnings.
//3 - Messages.
enum {
	verbosity_muted = -1,
	verbosity_errors = 0,
	verbosity_warnings = 1,
	verbosity_info = 2,
};
void set_verbosity(int verbosity);
void print_message(int level,char* format,...);
#define print_error(format,...) \
	print_message(verbosity_errors,format "\r\n" __VA_OPT__(,) __VA_ARGS__)
#define print_warn(format,...) \
	print_message(verbosity_warnings,format "\r\n"  __VA_OPT__(,) __VA_ARGS__)
#define print_info(format,...)\
	print_message(verbosity_info,format "\r\n" __VA_OPT__(,) __VA_ARGS__)

//aliasy
#define DEBUG_ERROR(...) DEBUG_ERR(__VA_ARGS__)

