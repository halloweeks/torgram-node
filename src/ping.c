#include "ping.h"
#include "connection.h"
#include "packet_enum.h"
#include "net_rw.h"
#include <time.h>

int handle_ping(Connection *c, const uint8_t *data, uint16_t len)
{
	(void)data;
	(void)len;
	
	uint8_t payload[8];
	
	write_u64(payload, (uint64_t)time(NULL));
	
	return SendPacket(c, _MSG_RESP_ACTIVE, payload, sizeof(payload));
}
