#ifndef RW_LOCK_H
#define RW_LOCK_H

#include <pthread.h>
#include <stdbool.h>

#include "my_rwlock.h"

typedef enum { RW_LOCK_MY, RW_LOCK_PTHREAD } RwLockKind;

typedef struct {
    RwLockKind kind;
    MyRwlock my;
    pthread_rwlock_t lib;
} RwLock;

bool rw_lock_init(RwLock *lock, RwLockKind kind);

void rw_lock_rdlock(RwLock *lock);

void rw_lock_wrlock(RwLock *lock);

void rw_lock_unlock(RwLock *lock);

void rw_lock_destroy(RwLock *lock);

#endif
