#include "connection.h"
#include "net_rw.h"

#include <errno.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <sys/epoll.h>
#include <sys/socket.h>

void DisconnectClient(int epoll_fd, Connection *c)
{
	if (!c) {
		return;
	}
	
	epoll_ctl(epoll_fd, EPOLL_CTL_DEL, c->sock, NULL);
	close(c->sock);
	free(c);
}

static bool epoll_mod(int epoll_fd, Connection *c, uint32_t events)
{
	struct epoll_event ev = {0};
	
	ev.events = events;
	ev.data.ptr = c;
	
	return epoll_ctl(epoll_fd, EPOLL_CTL_MOD, c->sock, &ev) == 0;
}

int SendPacket(Connection *c, uint16_t type, const uint8_t *payload, uint16_t len)
{
	PacketBuffer *out = &c->output;
	size_t total = 4 + (size_t)len;
	
	if (out->size + total > BUFFER_SIZE) {
		return -1;
	}
	
	write_u16(out->data + out->size,     (uint16_t)total);
	write_u16(out->data + out->size + 2, type);
	
	if (len > 0) {
		write_raw(out->data + out->size + 4, payload, len);
	}
	
	out->size += (uint16_t)total;
	
	return 0;
}

bool FlushOutput(int epoll_fd, Connection *c)
{
	PacketBuffer *out = &c->output;
	
	if (out->offset < out->size) {
		// One send per call; out->offset/size track what is left.
		ssize_t n = send(c->sock, out->data + out->offset, out->size - out->offset, MSG_NOSIGNAL);
		
		if (n > 0) {
			out->offset += (uint16_t)n;
		} else if (n == -1 && errno != EAGAIN && errno != EWOULDBLOCK && errno != EINTR) {
			return false;
		}
	}
	
	// Still data left: wait for EPOLLOUT only (stops reading).
	if (out->offset < out->size) {
		if (!c->write_blocked) {
			c->write_blocked = true;
			// return epoll_mod(epoll_fd, c, EPOLLOUT);
			return epoll_mod(epoll_fd, c, EPOLLIN | EPOLLOUT);
		}
		
		return true;
	}
	
	out->size = 0;
	out->offset = 0;
	
	// Buffer empty: back to EPOLLIN only.
	if (c->write_blocked) {
		c->write_blocked = false;
		return epoll_mod(epoll_fd, c, EPOLLIN);
	}
	
	return true;
}
