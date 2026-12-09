#include "initexitthread.h"
#include "debug.h"

#include <errno.h>
#include <stdio.h>
#include <string.h>

InitThread::InitThread (void) : PosixThread()
{
	Started = 0;
	Arg = NULL;
	Result = NULL;
}

InitThread::~InitThread (void)
{
	if (Started) Kill();
}

void InitThread::Run (void *arg)
{
	Arg = (InitArgument *) arg;
	pthread_t id;
	if (!Started)
	{
		Result = NULL;
		// Hawthorn: set before the thread starts (0.7.3 set it afterwards,
		// so a thread that was done first left it at 1 and the window
		// waited for it for ever).
		Started = 1;
		if (!pthread_create (&id, NULL, &InitMain, (void *) this))
		{
			pthread_detach (id);
			ThreadID = id;
		}
		else Started = 0;
	}
}

void *InitThread::InitMain (void *_obj)
{
	InitThread *obj = (InitThread *) _obj;
	obj->Result = new MailBox (obj->Arg->Pipe, (char *) obj->Arg->Name);
	obj->Started = 0;
	return (NULL);
}

ExitThread::ExitThread (void) : PosixThread()
{
	Started = 0;
	Box = NULL;
}

ExitThread::~ExitThread (void)
{
	if (Started) Kill();
}

void ExitThread::Run (void *arg)
{
	Box = (MailBox *) arg;
	pthread_t *id = new pthread_t;
	if (!Started)
	{
		Quit = false;
		if (!pthread_create (id, NULL, &ExitMain, (void *) this))
		{
			pthread_detach (*id);
			ThreadID = *id;
			Started = 1;
		}
	}
}

void ExitThread::Run (void *arg, bool q)
{
	Box = (MailBox *) arg;
	pthread_t id;
	if (!Started)
	{
		Quit = q;
		Started = 1;		// before the thread starts (see InitThread::Run)
		if (!pthread_create (&id, NULL, &ExitMain, (void *) this))
		{
			pthread_detach (id);
			ThreadID = id;
		}
		else Started = 0;
	}
}

void *ExitThread::ExitMain (void *arg)
{
	ExitThread *obj = (ExitThread *) arg;
	
	if (!obj->Quit) obj->Box->SaveMailBox();
	else obj->Box->Quit();
	obj->Started = 0;
	return NULL;
}

