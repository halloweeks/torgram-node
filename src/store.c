#include "store.h"
#include "net_rw.h"

#include <fcntl.h>
#include <stdio.h>
#include <time.h>
#include <unistd.h>
#include <sys/stat.h>

/*
 * messages.idx  one u64 per message: offset of its record in messages.dat.
 *               Message id N is entry N-1.
 * messages.dat  records one after another:
 *               u16 length, u64 unix time, message bytes
 *
 * A message is written to .dat first and .idx second, so the index never
 * points at data that was not written.
 */
#define RECORD_HEADER 10
#define INDEX_ENTRY    8

static int fd_dat = -1;
static int fd_idx = -1;
static uint64_t count;     // messages stored
static uint64_t dat_end;   // where the next record goes

static int read_at(int fd, void *buf, size_t n, uint64_t off)
{
	return pread(fd, buf, n, (off_t)off) == (ssize_t)n ? 0 : -1;
}

static int write_at(int fd, const void *buf, size_t n, uint64_t off)
{
	return pwrite(fd, buf, n, (off_t)off) == (ssize_t)n ? 0 : -1;
}

int StoreOpen(const char *dir)
{
	char path[256];
	struct stat st;
	
	mkdir(dir, 0700);   // already existing is fine
	
	snprintf(path, sizeof(path), "%s/messages.dat", dir);
	fd_dat = open(path, O_RDWR | O_CREAT, 0600);
	
	snprintf(path, sizeof(path), "%s/messages.idx", dir);
	fd_idx = open(path, O_RDWR | O_CREAT, 0600);
	
	if (fd_dat == -1 || fd_idx == -1 || fstat(fd_idx, &st) == -1) {
		perror("store open");
		return -1;
	}
	
	// Whole index entries only; a half written one is dropped below.
	count = (uint64_t)st.st_size / INDEX_ENTRY;
	dat_end = 0;
	
	if (count > 0) {
		uint8_t entry[INDEX_ENTRY];
		uint8_t head[RECORD_HEADER];
		
		if (read_at(fd_idx, entry, sizeof(entry), (count - 1) * INDEX_ENTRY) < 0) {
			fprintf(stderr, "store: cannot read index\n");
			return -1;
		}
		
		dat_end = read_u64(entry);
		
		if (read_at(fd_dat, head, sizeof(head), dat_end) < 0) {
			fprintf(stderr, "store: index points outside messages.dat\n");
			return -1;
		}
		
		dat_end += RECORD_HEADER + read_u16(head);
		
		if (fstat(fd_dat, &st) == -1 || (uint64_t)st.st_size < dat_end) {
			fprintf(stderr, "store: messages.dat is shorter than the index says\n");
			return -1;
		}
	}
	
	// Cut off whatever a crash left after the last complete message.
	if (ftruncate(fd_idx, (off_t)(count * INDEX_ENTRY)) == -1 ||
		ftruncate(fd_dat, (off_t)dat_end) == -1) {
		perror("store truncate");
		return -1;
	}
	
	return 0;
}

uint64_t StoreCount(void)
{
	return count;
}

uint64_t StoreAppend(const uint8_t *data, uint16_t len)
{
	uint8_t head[RECORD_HEADER];
	uint8_t entry[INDEX_ENTRY];
	
	if (len == 0 || len > MAX_MESSAGE_SIZE) {
		return 0;
	}
	
	write_u16(head,     len);
	write_u64(head + 2, (uint64_t)time(NULL));
	write_u64(entry,    dat_end);
	
	// If a write fails nothing is advanced; the next append overwrites it.
	if (write_at(fd_dat, head, sizeof(head), dat_end) < 0 ||
		write_at(fd_dat, data, len, dat_end + RECORD_HEADER) < 0 ||
		write_at(fd_idx, entry, sizeof(entry), count * INDEX_ENTRY) < 0) {
		perror("store append");
		return 0;
	}
	
	dat_end += RECORD_HEADER + len;
	
	return ++count;
}

int StoreRead(uint64_t id, uint64_t *time, uint8_t *out, uint16_t cap)
{
	uint8_t entry[INDEX_ENTRY];
	uint8_t head[RECORD_HEADER];
	
	if (id == 0 || id > count) {
		return -1;
	}
	
	if (read_at(fd_idx, entry, sizeof(entry), (id - 1) * INDEX_ENTRY) < 0) {
		return -1;
	}
	
	uint64_t off = read_u64(entry);
	
	if (read_at(fd_dat, head, sizeof(head), off) < 0) {
		return -1;
	}
	
	uint16_t len = read_u16(head);
	*time = read_u64(head + 2);
	
	if (len > cap) {
		return len;
	}
	
	if (read_at(fd_dat, out, len, off + RECORD_HEADER) < 0) {
		return -1;
	}
	
	return len;
}
