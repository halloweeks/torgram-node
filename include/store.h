#ifndef STORE_H
#define STORE_H

#include <stdint.h>

/* Largest message the node accepts (opaque ciphertext, in bytes). */
#define MAX_MESSAGE_SIZE 2048

/*
 * Message storage for the one group/channel this node hosts.
 * Messages get ids 1, 2, 3... in the order they arrive.
 * Every call is a few small pread()/pwrite() calls on regular files.
 */

/* Open (or create) the store in directory dir and repair a torn tail. 0 or -1. */
int StoreOpen(const char *dir);

/* Number of stored messages == id of the newest one (0 when empty). */
uint64_t StoreCount(void);

/* Append a message. Returns its id, or 0 on a bad length or disk error. */
uint64_t StoreAppend(const uint8_t *data, uint16_t len);

/*
 * Read message id. Returns its length, or -1 on error. The unix time it was
 * stored at goes to *time. The bytes are copied to out only if the length
 * is <= cap, so a result > cap means "does not fit, nothing copied".
 */
int StoreRead(uint64_t id, uint64_t *time, uint8_t *out, uint16_t cap);

#endif /* STORE_H */
