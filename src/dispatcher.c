#include "dispatcher.h"

#include "packet_enum.h"

/* Protocol modules */
#include "group.h"
#include "meta.h"
#include "ping.h"

/*
 * Direct lookup table: the packet type is the array index, so finding a
 * handler is one memory read (512 KiB on 64-bit). Unregistered types are
 * NULL and ignored.
 */
static PacketHandler dispatcher[65536];

void DispatcherInit(void)
{
	dispatcher[_MSG_REQUEST_META_DATA] = handle_meta_data;
	dispatcher[_MSG_REQUEST_ACTIVE]    = handle_ping;
	
	dispatcher[_MSG_REQUEST_SEND_MESSAGE]  = handle_send_msg;
	dispatcher[_MSG_REQUEST_PULL_MESSAGES] = handle_pull_messages;
	
	/*
	 * TODO (declare in group.h, implement in group.c, register here):
	 * rename, delete, kick/mute/ban,
	 * add/remove admin, transfer ownership, challenge submit.
	 */
}

int DispatchPacket(Connection *c, uint16_t type, const uint8_t *data, uint16_t len)
{
	PacketHandler handler = dispatcher[type];
	
	if (handler == NULL) {
		return 0;
	}
	
	return handler(c, data, len);
}
