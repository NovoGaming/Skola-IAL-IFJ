#include "logger.h"


//Define default verbosity.
#ifdef DEFAULT_VERBOSITY
//Was set, use that as default.
int verbosity_level = DEFAULT_VERBOSITY;
#else
//None was set, use "warning".
int verbosity_level = verbosity_warnings;
#endif

//Sets verbosity level.
//	All normal messages are checked against this threshold; if their level is higher (I.E. lower priority), it gets discarded.
//	All debug messages get printed, REGARDLESS of this threshold. (As long DEBUG is active via the -DDEBUG flag.)
void set_verbosity(int verbosity){
	verbosity_level = verbosity;
}

//Converting verbosity levels to types.
const char* message_type[] = {
	IN_RED("ERROR"),
	IN_YELLOW("WARN "),
	IN_BLUE("INFO ")
};

//TODO translate?
//Check verbosity level and print message if below threshold. Generic method, variants implemented via macros.
void print_message(int level,char* format,...){
	const char* str_type = IN_RED("[?????]");	//default state
	//setup argv
	va_list vfp_args;
	va_start(vfp_args,format);

	//If level within reasonable threshold, consider printing:
		//The sizeof/sizeof construct is used to determine the actual count of elements within the array.
	if(level >= 0 && level < sizeof(message_type) / sizeof(*message_type)){
		//If also within threshold, print
		if(level <= verbosity_level){
			//level first, message after
			fputs(message_type[level],stderr);
			vfprintf(stderr,format,vfp_args);
		}
		//cleanup
		va_end(vfp_args);
	}else{
		//If outside allowed range (mainly not in type table), print debug message,cleanup,return.
		//Happens regardless of threshold to weed out invalid logging levels ASAP.
		DEBUG_ERROR("Invalid logging level %i on the following format string: \"%s\"\r\n",level,format);
		va_end(vfp_args);
	}
	//Note on the order of checks - the first condition should always pass,
	//therefore it is a positive check. This way, gcc should implement it via branch-on-error
}
