#ifndef DISPATCHER_H
#define DISPATCHER_H

#include <stdint.h>

#include "connection.h"

/*
 * Packet handler.
 *
 * data points at the payload (the bytes after the 4 byte header) and len is
 * its exact length. The handler MUST NOT read outside [data, data + len).
 * data is only valid for the duration of the call.
 *
 * Return 0 on success, or -1 on a protocol violation, in which case the
 * connection is closed.
 */
typedef int (*PacketHandler)(
    Connection *c,
    const uint8_t *data,
    uint16_t len
);

/* Register the packet handlers. Call once at startup. */
void DispatcherInit(void);

/*
 * Dispatch a packet to its handler. Unregistered types are ignored (0).
 * Returns the handler's result.
 */
int DispatchPacket(
    Connection *c,
    uint16_t packet_type,
    const uint8_t *data,
    uint16_t len
);

#endif /* DISPATCHER_H */
