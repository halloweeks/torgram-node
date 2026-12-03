#include "meta.h"
#include "connection.h"
#include "net_rw.h"
#include "packet_enum.h"

typedef enum {
	_NODE_INVALID = 0,
	_NODE_USER,
	_NODE_CHANNEL,
	_NODE_GROUP,
	_NODE_BOT
} NodeType;

#define NODE_TYPE   _NODE_BOT
#define NODE_NAME   "Torgram Bot"
#define NODE_ABOUT  "Official Torgram Bot."

#define NAME_LEN    (sizeof(NODE_NAME) - 1)
#define ABOUT_LEN   (sizeof(NODE_ABOUT) - 1)

_Static_assert(NAME_LEN  <= 255, "node name length must fit in a u8");
_Static_assert(ABOUT_LEN <= 255, "node about length must fit in a u8");

/*
 * Response payload:
 *   u16 protocol version
 *   u8  node type
 *   u8  name length
 *   u8  about length
 *   name, about (no terminators)
 */
int handle_meta_data(Connection *c, const uint8_t *data, uint16_t len)
{
	(void)data;
	(void)len;
	
	uint8_t payload[5 + NAME_LEN + ABOUT_LEN];
	
	write_u16(payload,     TORGRAM_PROTOCOL_VERSION);
	write_u8( payload + 2, NODE_TYPE);
	write_u8( payload + 3, NAME_LEN);
	write_u8( payload + 4, ABOUT_LEN);
	write_raw(payload + 5,            NODE_NAME,  NAME_LEN);
	write_raw(payload + 5 + NAME_LEN, NODE_ABOUT, ABOUT_LEN);
	
	return SendPacket(c, _MSG_RESP_META_DATA, payload, sizeof(payload));
}
