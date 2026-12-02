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

#include "posixthread.h"
#include <stdio.h>
#include <pthread.h>
#include <signal.h>

PosixThread::PosixThread (void)
{
	Started = 0;
	ThreadID = (pthread_t) 0;
}

PosixThread::~PosixThread (void)
{
	Kill();
}

void PosixThread::Kill (void)
{
	if (Started)
	{
		pthread_kill (ThreadID, SIGKILL);
		pthread_join (ThreadID, NULL);
		Started = 0;
	}
}

void PosixThread::Run (void */*data*/)
{
}

