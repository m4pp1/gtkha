#include "Message/Message.h"
#include "Message/MessageDebug.h"

Message::~Message()
{
	#ifdef MESSAGE_DEBUG
	printf("Msg %p: Destructing\n", this);
	#endif
}
