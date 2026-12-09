#include <stdio.h>
#include "status.h"
#include <time.h>
#include <sys/types.h>
#include <string.h>
#include <strings.h>

MailJob::MailJob (const char *name)
{
	snprintf (_Owner, sizeof (_Owner), "%s", name);
	strcpy (_Status, "Job started");
	_Progress = 0;
	_XFer = 0;
	_Changed = true;
	Started = time (NULL);
}

MailJob::~MailJob (void)
{
}

JobList::JobList (void)
{
	Lock = new ASemaphore ("joblist");

	for (int i=0;i<32;++i)
	{
		Queue[i] = NULL;
	}
}

JobList::~JobList (void)
{
	for (int i=0;i<32;++i)
		if (Queue[i]) EndJob(i);
}


int JobList::NewJob (const char *owner)
{
	Lock->LockRW();
		int i = 0;
		while ( (i<32) && (Queue[i]!=NULL) ) ++i;
		if (i>=32)
		{
			Lock->UnlockRW();
			return -1;
		}
		if (Queue[i])
		{
			i = 0;
			while ( (i<32) && (Queue[i]) ) ++i;
			if (i>=32)
			{
				Lock->UnlockRW();
				return -1;
			}
		}
		Queue[i] = new MailJob (owner);
	Lock->UnlockRW();
	return i;
}

void JobList::EndJob (int jid)
{
	if (jid < 0) return;

	Lock->LockRW();
		if (Queue[jid & 0x1f])
		{
			delete (Queue[jid & 0x1f]);
			Queue[jid & 0x1f] = NULL;
		}
	Lock->UnlockRW();
}

void JobList::Stat (int jid, const char *stat)
{
	if (jid < 0) return;

	Lock->LockRW();
	if (Queue[jid & 0x1f])
	{
		snprintf (Queue[jid & 0x1f]->_Status, sizeof (Queue[jid & 0x1f]->_Status), "%s", stat);
		Queue[jid & 0x1f]->_Changed = true;
		//Queue[jid & 0x1f] = NULL;
	}
	Lock->UnlockRW();
}

void JobList::Progress (int jid, int val)
{
	if (jid < 0) return;
	if (val>100) val=100;
	if (val<0) val=0;

	Lock->LockRW();
	if (Queue[jid & 0x1f])
	{
		if (val != Queue[jid & 0x1f]->_Progress) Queue[jid & 0x1f]->_Changed = true;
		Queue[jid & 0x1f]->_Progress = val;
	}
	Lock->UnlockRW();
}

int JobList::Progress (int jid)
{
	if (jid < 0) return 0;

	Lock->LockR();
	MailJob *J = Queue[jid & 0x1f];
	auto v = J ? J->_Progress : 0;
	Lock->UnlockR();
	return v;
}

bool JobList::Changed (int jid)
{
	if (jid < 0) return false;
	
	bool res = false;
	
	Lock->LockRW();
	if (Queue[jid & 0x1f])
	{
		res = Queue[jid & 0x1f]->_Changed;
		Queue[jid & 0x1f]->_Changed = false;
	}
	Lock->UnlockRW();
	return res;
}

void JobList::XFer (int jid, int val)
{
	if (jid < 0) return;

	Lock->LockRW();
	if (Queue[jid & 0x1f])
	{
		if (val != Queue[jid & 0x1f]->_XFer) Queue[jid & 0x1f]->_Changed = true;
		Queue[jid & 0x1f]->_XFer = val;
	}
	Lock->UnlockRW();
}

int JobList::XFer (int jid)
{
	if (jid < 0) return 0;

	Lock->LockR();
	MailJob *J = Queue[jid & 0x1f];
	auto v = J ? J->_XFer : 0;
	Lock->UnlockR();
	return v;
}

time_t JobList::Started (int jid)
{
	if (jid < 0) return (time_t) 0;

	Lock->LockR();
	MailJob *J = Queue[jid & 0x1f];
	auto v = J ? J->Started : (time_t) 0;
	Lock->UnlockR();
	return v;
}

// Everything the status line shows of a job, copied under the lock
// (Hawthorn: 0.7.3 handed out pointers into a job that the mail thread
// could end and free meanwhile). False if there is no such job.
bool JobList::Snapshot (int jid, std::string &owner, std::string &stat, int &progress, int &xfer, time_t &started)
{
	if (jid < 0) return false;
	Lock->LockR();
	MailJob *J = Queue[jid & 0x1f];
	if (J)
	{
		owner = J->_Owner;
		stat = J->_Status;
		progress = J->_Progress;
		xfer = J->_XFer;
		started = J->Started;
	}
	Lock->UnlockR();
	return J != NULL;
}
