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

#include <fcntl.h>
#include <sys/stat.h>
#include <unistd.h>
#include <string.h>
#include <strings.h>
#include <stdlib.h>
#include <stdio.h>
#include <stdarg.h>
#include "var.h"
#include <string>
#include "reg.h"
#include "wordlist.h"
#include "checksum.h"

//#include "semaphore.h"

char *Var::Get_char_tree (int amount, ...)
{
	char *vlu;
	int pos = 0;
	Var *X = this;
	
	va_list ap;
	va_start (ap, amount);
		pos += 1;
		while (pos < amount)
		{
			X = X->Get_collection (va_arg (ap, char *));
			++pos;
		}
		vlu = X->Get_char (va_arg (ap, char *));
	va_end(ap);

	return (vlu);			
}

void Var::Set_char_tree (const char *path, const char *value)
{
	Var *X;
	int i;
	WordList *W = new WordList;
	
	if (strchr (path, '/')) W->MakeGeneric ((char *) path, '/');
	else W->MakeGeneric ((char *) path, '.');
	
	X = this;
	
	for (i=0; i<(W->Count)-1; ++i)
	{
		X = X->Get_collection (W->Get(i));
	}
	
	X->Set_char (W->Get(i), value);
	delete (W);
}

void Var::Set_char_tree (const char */*value*/, int /*amount*/, const char */*node*/, ...)
{
//	int pos = 0;
//	Var *X = this;
}

WordList *Var::GatherValues (void)
{
	Lock.LockR();
	
	Value *myValue;
	WordList *result = new WordList;
	
	myValue = First;
	while (myValue)
	{
		result->Add (myValue->Get_char());
		myValue = myValue->Next;
	}
	Lock.UnlockR();
	return result;
}

void Var::Load (const char *fname)
{
	FILE *F = fopen (fname, "r");
	
	if (F)
	{
		Load (F);
		fclose (F);
	}
	else
	{
		printf ("Load error: %s\n", fname);
	}
}

// Hawthorn: lines, names and values of any length (0.7.3 read lines in
// 1 KB pieces into fixed buffers, which a long name or value overran).
static bool read_line (FILE *F, std::string &line)
{
	line.clear ();
	int ch;
	while ((ch = getc (F)) != EOF)
	{
		if (ch == '\n') return true;
		line += (char) ch;
	}
	return !line.empty ();
}

void Var::Load (FILE *F)
{
	std::string line;
	while (read_line (F, line))
	{
		const char *Buffer = line.c_str ();
		if ((strchr (Buffer, '}') && !(strchr (Buffer, '\"')))) break;
		else if (strchr (Buffer, '='))
		{
			size_t ps = 0, n = line.size ();
			while (ps < n && (unsigned char) Buffer[ps] <= ' ') ++ps;
			if (ps >= n) continue;
			size_t start = ps;
			while (ps < n && (unsigned char) Buffer[ps] > ' ' && Buffer[ps] != '=') ++ps;
			std::string name = line.substr (start, ps - start);
			while (ps < n && Buffer[ps] != '=') ++ps;
			if (ps < n) ++ps;
			while (ps < n && (unsigned char) Buffer[ps] <= ' ') ++ps;
			if (ps < n && Buffer[ps] == '\"') ++ps;
			// \" \\ \n \r are escapes (see Save); any other backslash is
			// kept as it is, as files written by earlier versions have them.
			std::string value;
			while (ps < n && Buffer[ps] != '\"' && (unsigned char) Buffer[ps] >= ' ')
			{
				if (Buffer[ps] == '\\' && ps + 1 < n)
				{
					char e = Buffer[ps+1];
					if (e == '"' || e == '\\') { value += e; ps += 2; continue; }
					if (e == 'n') { value += '\n'; ps += 2; continue; }
					if (e == 'r') { value += '\r'; ps += 2; continue; }
				}
				value += Buffer[ps++];
			}
			Set_char (name.c_str (), value.c_str ());
		}
		else if (strchr (Buffer, '{'))
		{
			// Hawthorn: the name is everything before the opening
			// brace, so names may contain spaces (folders named after IMAP or Maildir folders).
			size_t ps = 0;
			while (Buffer[ps] && (unsigned char) Buffer[ps] <= ' ') ++ps;
			size_t end = strrchr (Buffer, '{') - Buffer;
			while (end > ps && (unsigned char) Buffer[end-1] <= ' ') --end;
			Get_collection (line.substr (ps, end - ps).c_str ())->Load (F);
		}
	}
}

void Var::Save (const char *fname)
{
//	Value *myValue;
	FILE *F;
	
	// Private to the user: the settings hold passwords (Hawthorn).
	int fd = open (fname, O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, 0600);
	if (fd >= 0)
	{
		fchmod (fd, 0600);		// also for a file that was there before
		F = fdopen (fd, "w");
		if (!F) { close (fd); return; }
		Save (F, 0);
		fclose (F);
	}
}

void Var::Save (FILE *F, int indent)
{
	Value *myValue = First;
	int i;
	
	while (myValue)
	{
		for (i=0;i<indent;++i) fputc (' ',F);
		if (myValue->Get_type() == VT_COLLECTION)
		{
			fprintf (F, "%s {\n", myValue->Name);
			myValue->Get_collection()->Save (F, indent+4);
			for (i=0;i<indent;++i) fputc (' ',F);
			fprintf (F, "}\n");
		}
		else
		{
			// Hawthorn: quotes, backslashes and line breaks escaped, so a
			// value with them reads back whole (0.7.3 cut it at the quote).
			fprintf (F, "%s = \"", myValue->Name);
			for (const char *s = myValue->Get_char(); s && *s; ++s)
			{
				if (*s == '"' || *s == '\\') { fputc ('\\', F); fputc (*s, F); }
				else if (*s == '\n') fputs ("\\n", F);
				else if (*s == '\r') fputs ("\\r", F);
				else fputc (*s, F);
			}
			fputs ("\"\n", F);
		}
		myValue = myValue->Next;
	}
}

void Var::CopyTo (Var *dest)
{
	Value *myValue = First;
	
	dest->Clear();
	
	while (myValue)
	{
//		myValue->CopyTo (dest);
		myValue = myValue->Next;
	}
}
