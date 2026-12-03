#ifndef GROUP_H
#define GROUP_H

#include <stdint.h>

struct Connection;

/*
 * _MSG_REQUEST_SEND_MESSAGE
 *   request: the message bytes (1..MAX_MESSAGE_SIZE)
 *   answer : _MSG_RESP_SEND_MESSAGE  u64 id
 */
int handle_send_msg(struct Connection*, const uint8_t*, uint16_t);

/*
 * _MSG_REQUEST_PULL_MESSAGES: messages with id > after_id, oldest first.
 *   request: u64 after_id, u8 max_count
 *   answer : _MSG_RESP_PULL_MESSAGES
 *              u64 newest_id   (id of the newest message on the node)
 *              u8  count
 *              count x { u64 id, u16 length, u64 unix time, message bytes }
 * Fewer than max_count messages are returned if they do not fit in one
 * packet; ask again with after_id = last id received until it reaches
 * newest_id.
 */
int handle_pull_messages(struct Connection*, const uint8_t*, uint16_t);

#endif
