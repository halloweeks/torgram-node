#ifndef PING_H
#define PING_H

#include <stdint.h>

struct Connection;

/* _MSG_REQUEST_ACTIVE: keep-alive; answered with _MSG_RESP_ACTIVE carrying the node's unix time (u64). */
int handle_ping(struct Connection*, const uint8_t*, uint16_t);

#endif
