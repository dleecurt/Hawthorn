#ifndef _SEMAPHORE_H
#define _SEMAPHORE_H 1
#include <pthread.h>
#include <atomic>
#include <thread>

// A reader/writer lock (LockR/LockRW) and, separately, a plain mutex
// (LockOnce). Neither is recursive for writing. Hawthorn: the R/W lock is the
// system's pthread_rwlock; 0.7.3's own lock slept in a loop whose sleep grew
// with every wait and never shrank, so the program froze more and more the
// longer it ran.
class ASemaphore
{
	public:
							 ASemaphore (void);
							 ASemaphore (const char *);
							~ASemaphore (void);
		
		void				 LockOnce (void);
		void				 UnlockOnce (void);
		int					 TrylockOnce (void);
		void				 LockR (void);
		void				 LockR (const char *);
		void				 LockRW (void);
		void				 UnlockR (void);
		void				 UnlockRW (void);
		void				 RelockRW (void);
		void				 RelockR (void);
		// True when the calling thread holds the write lock (for code that
		// can run both with and without it, such as MailBox::GrimReaper).
		bool				 WrittenByMe (void) const;
		
	private:
		void				 Init (const char *);
		pthread_mutex_t		 mutex;
		pthread_rwlock_t	 rwlock;
		const char			*debugname;
		std::atomic<std::thread::id> writer;

		ASemaphore (const ASemaphore &) = delete;
		ASemaphore &operator= (const ASemaphore &) = delete;
};

#define LOCK_NONE			0x00
#define PO_LOCK_READ			0x01
#define PO_LOCK_WRITE			0x02
#define LOCK_PREWRITE		0x03
#define LOCK_READYWRITE		0x04
#define LOCK_WRITEPREWRITE	0x05
#endif
