#ifndef PACKET_ENUM_H
#define PACKET_ENUM_H

#include <stddef.h>
#include <stdint.h>

/*
 * Network protocol packet types.
 *
 * Values are explicit because they are part of the wire protocol: never
 * renumber an existing entry, only add new ones.
 */
typedef enum {
	_MSG_INVALID                = 0,
	
	_MSG_REQUEST_META_DATA      = 500,
	_MSG_RESP_META_DATA         = 501,
	
	_MSG_REQUEST_ACTIVE         = 1024,
	_MSG_RESP_ACTIVE            = 1025,
	
	_MSG_REQUEST_SEND_MESSAGE   = 1026,
	_MSG_RESP_SEND_MESSAGE            ,
	
	_MSG_REQUEST_DELETE_MESSAGE       ,
	_MSG_RESP_DELETE_MESSAGE          ,
	
	_MSG_EVENT_MESSAGE                ,
	
	_MSG_REQUEST_PULL_MESSAGES        ,
	_MSG_RESP_PULL_MESSAGES           ,
	
	_MSG_REQUEST_KICK_MEMBER,
	_MSG_REQUEST_MUTE_MEMBER,
	
} packet_type_t;

#endif /* PACKET_ENUM_H */
