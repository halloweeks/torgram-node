#ifndef META_H
#define META_H

#include <stdint.h>

struct Connection;

/* Version of the wire protocol. */
#define TORGRAM_PROTOCOL_VERSION  1

/*
 * _MSG_REQUEST_META_DATA: the node describes itself.
 * Answered with _MSG_RESP_META_DATA; any request payload is ignored.
 */
int handle_meta_data(struct Connection*, const uint8_t*, uint16_t);

#endif
