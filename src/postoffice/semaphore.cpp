//===============================================================================
// POSTOFFICE - X11 Office Communication Handler
// ---------------------------------------------
// All sourcecode, unless differently annotated, written by Pim van Riezen
// Sourcecode and resulting binaries are covered by the GNU General Public
// License, version 3 or later (GNU GPL; converted from the GNU LGPL 2.1 as
// its section 3 allows). For the literal text see the file LICENSE.
// 
// Copyright (C) 1999 Mad Sciene Labs - Rotterdam, The Netherlands
//===============================================================================

#include "semaphore.h"
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#ifdef PO_LOCK_DEBUG
// Test builds: every unlock must match a lock this thread took.
#include <map>
static thread_local std::map<const void *, int> held_r, held_w;
static void held_take (std::map<const void *, int> &m, const void *s) { ++m[s]; }
static void held_drop (std::map<const void *, int> &m, const void *s, const char *what, const char *name)
{
	if (m[s] <= 0) { fprintf (stderr, "hawthorn: %s of lock %s that this thread does not hold\n", what, name); abort (); }
	--m[s];
}
static void held_none (const void *s, bool write, const char *name)
{
	if (held_w[s] > 0 || (write && held_r[s] > 0))
	{ fprintf (stderr, "hawthorn: lock %s taken again by the thread holding it\n", name); abort (); }
}
#define FRESH(write) held_none (this, write, debugname)
#define TAKE(m) held_take (m, this)
#define DROP(m, what) held_drop (m, this, what, debugname)
#else
#define FRESH(write) ((void) 0)
#define TAKE(m) ((void) 0)
#define DROP(m, what) ((void) 0)
#endif

static void lock_failed (const char *what, const char *name, int err)
{
	fprintf (stderr, "hawthorn: %s on lock %s failed: %s\n", what, name, strerror (err));
	abort ();
}

void ASemaphore::Init (const char *dname)
{
	debugname = dname;
	writer.store (std::thread::id ());
	pthread_mutex_init (&mutex, NULL);
	pthread_rwlockattr_t attr;
	pthread_rwlockattr_init (&attr);
#if defined (__GLIBC__)
	// glibc lets new readers in ahead of a waiting writer unless told
	// otherwise; 0.7.3's lock let the writer go first. (The BSDs prefer
	// writers already.)
	pthread_rwlockattr_setkind_np (&attr, PTHREAD_RWLOCK_PREFER_WRITER_NONRECURSIVE_NP);
#endif
	int r = pthread_rwlock_init (&rwlock, &attr);
	pthread_rwlockattr_destroy (&attr);
	if (r) lock_failed ("init", debugname, r);
}

ASemaphore::ASemaphore (void) { Init ("unidentified"); }
ASemaphore::ASemaphore (const char *dname) { Init (dname ? dname : "unidentified"); }

ASemaphore::~ASemaphore (void)
{
	pthread_rwlock_destroy (&rwlock);
	pthread_mutex_destroy (&mutex);
}

void ASemaphore::LockOnce (void) { pthread_mutex_lock (&mutex); }
void ASemaphore::UnlockOnce (void) { pthread_mutex_unlock (&mutex); }
int ASemaphore::TrylockOnce (void) { return pthread_mutex_trylock (&mutex) == 0; }

void ASemaphore::LockR (void)
{
	FRESH (false);
	int r = pthread_rwlock_rdlock (&rwlock);
	if (r) lock_failed ("read lock", debugname, r);
	TAKE (held_r);
}

void ASemaphore::LockR (const char * /*locker*/) { LockR (); }

void ASemaphore::LockRW (void)
{
	FRESH (true);
	int r = pthread_rwlock_wrlock (&rwlock);
	if (r) lock_failed ("write lock", debugname, r);
	writer.store (std::this_thread::get_id ());
	TAKE (held_w);
}

void ASemaphore::UnlockR (void)
{
	DROP (held_r, "read unlock");
	pthread_rwlock_unlock (&rwlock);
}

void ASemaphore::UnlockRW (void)
{
	DROP (held_w, "write unlock");
	writer.store (std::thread::id ());
	pthread_rwlock_unlock (&rwlock);
}

bool ASemaphore::WrittenByMe (void) const
{
	return writer.load () == std::this_thread::get_id ();
}

// From a read lock to a write lock. Not atomic (it never was): others may
// write in between.
void ASemaphore::RelockRW (void)
{
	UnlockR ();
	LockRW ();
}

// From a write lock to a read lock; others may write in between.
void ASemaphore::RelockR (void)
{
	UnlockRW ();
	LockR ();
}
