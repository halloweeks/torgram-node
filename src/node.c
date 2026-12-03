#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <unistd.h>
#include <errno.h>
#include <fcntl.h>
#include <sys/socket.h>
#include <sys/epoll.h>
#include <netinet/in.h>

#include "connection.h"
#include "net_rw.h"
#include "dispatcher.h"
#include "store.h"

#define PORT 8080
#define MAX_EVENTS 64
#define DATA_DIR "data"

static int set_nonblocking(int fd) {
	int flags = fcntl(fd, F_GETFL, 0);
	
	if (flags == -1) {
		return -1;
	}
	
	return fcntl(fd, F_SETFL, flags | O_NONBLOCK);
}

/*
 * Listen on loopback only: the node is reached through its Tor onion
 * service, never directly from the network.
 */
static int CreateListener(void)
{
	int opt = 1;
	struct sockaddr_in addr;
	
	int fd = socket(AF_INET, SOCK_STREAM, 0);
	
	if (fd == -1) {
		perror("socket");
		return -1;
	}
	
	setsockopt(fd, SOL_SOCKET, SO_REUSEADDR, &opt, sizeof(opt));
	
	memset(&addr, 0, sizeof(addr));
	addr.sin_family = AF_INET;
	addr.sin_addr.s_addr = htonl(INADDR_LOOPBACK);
	addr.sin_port = htons(PORT);
	
	if (set_nonblocking(fd) == -1 ||
		bind(fd, (struct sockaddr *)&addr, sizeof(addr)) == -1 ||
		listen(fd, SOMAXCONN) == -1) {
		perror("listener");
		close(fd);
		return -1;
	}
	
	return fd;
}

static void AcceptClients(int epoll_fd, int server_fd)
{
	while (1) {
		int client_fd = accept(server_fd, NULL, NULL);
		
		if (client_fd == -1) {
			if (errno == EINTR) {
				continue;
			}
			
			if (errno != EAGAIN && errno != EWOULDBLOCK) {
				perror("accept");
			}
			
			return;
		}
		
		Connection *c = calloc(1, sizeof(Connection));
		
		if (!c || set_nonblocking(client_fd) == -1) {
			close(client_fd);
			free(c);
			continue;
		}
		
		c->sock = client_fd;
		c->state = CLIENT_CONNECTED;
		
		struct epoll_event event = {0};
		event.events = EPOLLIN;
		event.data.ptr = c;
		
		if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, client_fd, &event) == -1) {
			perror("epoll_ctl client");
			close(client_fd);
			free(c);
			continue;
		}
		
		printf("Client connected: fd=%d\n", client_fd);
	}
}

/*
 * Dispatch every complete packet in the receive buffer.
 * Returns false if the client broke the protocol and must be dropped.
 */
static bool ProcessConnection(Connection *c)
{
	PacketStream *s = &c->stream;
	
	while (s->read_pos - s->parse_pos >= 4) {
		s->packet_size = read_u16(s->buffer + s->parse_pos);
		s->packet_type = read_u16(s->buffer + s->parse_pos + 2);
		
		if (s->packet_size < 4 || s->packet_size > BUFFER_SIZE) {
			return false;
		}
		
		// Rest of the packet has not arrived yet.
		if (s->read_pos - s->parse_pos < s->packet_size) {
			break;
		}
		
		if (DispatchPacket(c, s->packet_type, s->buffer + s->parse_pos + 4, s->packet_size - 4) < 0) {
			return false;
		}
		
		s->parse_pos += s->packet_size;
	}
	
	// Move the unfinished packet (if any) to the front.
	if (s->parse_pos > 0) {
		memmove(s->buffer, s->buffer + s->parse_pos, s->read_pos - s->parse_pos);
		s->read_pos -= s->parse_pos;
		s->parse_pos = 0;
	}
	
	return true;
}

static void HandleRead(int epoll_fd, Connection *c)
{
	PacketStream *s = &c->stream;
	
	ssize_t ret = recv(c->sock, s->buffer + s->read_pos, BUFFER_SIZE - s->read_pos, 0);
	
	if (ret == -1 && (errno == EAGAIN || errno == EWOULDBLOCK || errno == EINTR)) {
		return;
	}
	
	if (ret <= 0) {
		printf("Client disconnected: fd=%d\n", c->sock);
		DisconnectClient(epoll_fd, c);
		return;
	}
	
	s->read_pos += ret;
	
	if (!ProcessConnection(c) || !FlushOutput(epoll_fd, c)) {
		DisconnectClient(epoll_fd, c);
	}
}

int main(void) {
	struct epoll_event events[MAX_EVENTS];
	
	DispatcherInit();
	
	if (StoreOpen(DATA_DIR) == -1) {
		return EXIT_FAILURE;
	}
	
	int server_fd = CreateListener();
	
	if (server_fd == -1) {
		return EXIT_FAILURE;
	}
	
	int epoll_fd = epoll_create1(0);
	
	if (epoll_fd == -1) {
		perror("epoll_create1");
		close(server_fd);
		return EXIT_FAILURE;
	}
	
	// The listener is the only entry with data.ptr == NULL.
	struct epoll_event event = {0};
	event.events = EPOLLIN;
	
	if (epoll_ctl(epoll_fd, EPOLL_CTL_ADD, server_fd, &event) == -1) {
		perror("epoll_ctl");
		close(epoll_fd);
		close(server_fd);
		return EXIT_FAILURE;
	}
	
	printf("TCP server listening on 127.0.0.1:%d...\n", PORT);
	
	while (1) {
		int n = epoll_wait(epoll_fd, events, MAX_EVENTS, -1);
		
		printf("event\n");
		if (n == -1) {
			if (errno == EINTR) {
				continue;
			}
			
			perror("epoll_wait");
			break;
		}
		
		for (int i = 0; i < n; i++) {
			Connection *c = events[i].data.ptr;
			uint32_t ev = events[i].events;
			
			if (c == NULL) {
				AcceptClients(epoll_fd, server_fd);
				continue;
			}
			
			if (ev & (EPOLLERR | EPOLLHUP | EPOLLRDHUP)) {
				DisconnectClient(epoll_fd, c);
				continue;
			}
			
			if (ev & EPOLLIN) {
				HandleRead(epoll_fd, c);
			}
			
			if (ev & EPOLLOUT) {
				if (!FlushOutput(epoll_fd, c)) {
					DisconnectClient(epoll_fd, c);
					continue;
				}
			}
			
		}
	}
	
	close(epoll_fd);
	close(server_fd);
	
	return EXIT_SUCCESS;
}
