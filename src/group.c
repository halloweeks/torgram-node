#include "group.h"
#include "connection.h"
#include "net_rw.h"
#include "packet_enum.h"
#include "store.h"

#define PULL_HEADER   9    // u64 newest_id + u8 count
#define ENTRY_HEADER  18   // u64 id + u16 length + u64 time

int handle_send_msg(Connection *c, const uint8_t *data, uint16_t len)
{
	// TODO: only accept senders the node allows (owners / members) once
	// authentication exists. For now anyone connected can post.
	uint64_t id = StoreAppend(data, len);
	
	if (id == 0) {
		return -1;
	}
	
	uint8_t payload[8];
	
	write_u64(payload, id);
	
	// TODO: push _MSG_EVENT_MESSAGE to the other connected members.
	return SendPacket(c, _MSG_RESP_SEND_MESSAGE, payload, sizeof(payload));
}

int handle_pull_messages(Connection *c, const uint8_t *data, uint16_t len)
{
	if (len != 9) {
		return -1;
	}
	
	uint64_t total = StoreCount();
	uint64_t after = read_u64(data);
	uint8_t  max   = read_u8(data + 8);
	
	if (after > total) {
		after = total;
	}
	
	// Whatever room is left in the output buffer after the packet header.
	int room = BUFFER_SIZE - 4 - c->output.size;
	
	if (room < PULL_HEADER) {
		return -1;
	}
	
	uint8_t payload[BUFFER_SIZE];
	int used = PULL_HEADER;
	uint8_t count = 0;
	
	for (uint64_t id = after + 1; id <= total && count < max; id++) {
		if (room - used < ENTRY_HEADER) {
			break;
		}
		
		uint8_t *entry = payload + used;
		uint64_t t;
		int n = StoreRead(id, &t, entry + ENTRY_HEADER, (uint16_t)(room - used - ENTRY_HEADER));
		
		if (n < 0) {
			return -1;
		}
		
		// Does not fit in this packet: the client asks again for the rest.
		if (n > room - used - ENTRY_HEADER) {
			break;
		}
		
		write_u64(entry,      id);
		write_u16(entry + 8,  (uint16_t)n);
		write_u64(entry + 10, t);
		
		used += ENTRY_HEADER + n;
		count++;
	}
	
	write_u64(payload, total);
	write_u8( payload + 8, count);
	
	return SendPacket(c, _MSG_RESP_PULL_MESSAGES, payload, (uint16_t)used);
}
