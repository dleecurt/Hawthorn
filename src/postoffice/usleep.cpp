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

#include <sys/types.h>
#include <time.h>
#include "usleep.h"
#include <unistd.h>
#include <sys/types.h>
#include <sys/time.h>
#include <stdio.h>

void _usleep (unsigned int usec)
{
	struct timeval timeout;
	
	timeout.tv_sec = (time_t) 0;
	
	timeout.tv_usec = usec;
	select (0, NULL, NULL, NULL, &timeout);
}
