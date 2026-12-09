#ifndef _POSIXTHREAD_H
#define _POSIXTHREAD_H 1

#include <pthread.h>
#include <atomic>

class PosixThread
{
	public:
							 PosixThread (void);
		virtual				~PosixThread (void);

		virtual void		 Run (void *);
		void				 Kill (void);

		pthread_t			 ThreadID;
		std::atomic<int>	 Started;		// read by other threads (Hawthorn: atomic)
};

#endif
