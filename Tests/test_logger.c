
#include "test_logger.h"

#include "../Src/Logger/logger.h"

int test_logger(){
	DEBUG_ERR("Not good!");
	DEBUG_WARN("Warning!");
	DEBUG_INFO("2+2 = %i",4);
	print_message(99,1,"Invalid message to check that it does fail,2+2 = %i\r\n",4);
	return 0;
}
