#ifndef CONNECTION_H
#define CONNECTION_H

#include <stdbool.h>
#include <stddef.h>
#include <stdint.h>

#define BUFFER_SIZE 4096

/*
 * Wire format (little-endian), one packet:
 *
 *   u16 packet_size   total size including this 4 byte header
 *   u16 packet_type   see packet_enum.h
 *   ... payload (packet_size - 4 bytes)
 */

typedef enum {
	CLIENT_DISCONNECTED = 0,
	CLIENT_CONNECTED
} ConnectionState;

typedef struct {
	uint16_t packet_size;
	uint16_t packet_type;
	uint32_t sequence_id;
	uint8_t buffer[BUFFER_SIZE];
	size_t read_pos;
	size_t parse_pos;
} PacketStream;

typedef struct {
	uint8_t data[BUFFER_SIZE];
	uint16_t size;
	uint16_t offset;
} PacketBuffer;

typedef struct {
	// ed25519 pubkey
	uint8_t public_key[32];
} Authentication;

typedef struct Connection {
	int sock;
	ConnectionState state;
	PacketStream stream;
	PacketBuffer output;
	uint32_t permission;
	bool write_blocked;   // true while waiting for EPOLLOUT
	Authentication auth;
} Connection;

/* Close the socket and free the connection. c must not be used afterwards. */
void DisconnectClient(int epoll_fd, Connection *c);

/*
 * Queue one packet (header + payload) on c->output.
 * Returns 0, or -1 if it does not fit (the client is not reading its
 * replies; the caller should drop the connection).
 */
int SendPacket(Connection *c, uint16_t type, const uint8_t *payload, uint16_t len);

/*
 * Call send() once for the queued output; c->output.offset/size keep what
 * is left. While data remains, epoll waits for EPOLLOUT only (no reading);
 * when the buffer is empty it goes back to EPOLLIN only.
 * Returns false on a socket error; the caller should drop the connection.
 */
bool FlushOutput(int epoll_fd, Connection *c);

#endif /* CONNECTION_H */
