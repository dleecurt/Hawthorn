//===============================================================================
// MailHandler (Hawthorn)
// ----------------------------
// The defaults of the mailbox protocol interface (see mailhandler.h), and
// the handler for mailboxes whose protocol is not available.
// GNU GPL version 3 or later, like the rest of Hawthorn.
//===============================================================================

#include "mailbox.h"
#include "var.h"

MailHandler::~MailHandler (void)
{
}

void MailHandler::OpenConnection (void)
{
}

void MailHandler::CloseConnection (void)
{
}

void MailHandler::GetBody (char * /*msgid*/)
{
}

void MailHandler::CheckGroup (const char * /*group*/)
{
}

void MailHandler::DeleteMessage (char * /*msgid*/)
{
}

void MailHandler::Expire (void)
{
}

UnavailableHandler::UnavailableHandler (MailBox *_Parent, Var *_Parameters, const char *what)
	: What (what), Told (false)
{
	Parent = _Parent;
	Parameters = new Var (_Parameters);
	ConnectionOpen = 0;
}

UnavailableHandler::~UnavailableHandler (void)
{
	delete Parameters;
}

void UnavailableHandler::CheckGroup (const char * /*group*/)
{
	if (Told) return;
	Told = true;
	std::string note;
	if (What == "IMAP4")
		note = std::string (Parent->Name) + " is an " + What + " mailbox, but this Hawthorn"
			   " was built without " + What + " support (libetpan was not found when it was built;"
			   " install libetpan-dev and build again). The mailbox's settings are kept.";
	else
		note = std::string (Parent->Name) + " is a mailbox of a kind (\"" + What + "\") that this"
			   " Hawthorn does not support. Change its protocol in Config, or delete it there.";
	Parent->ToUI->PostMessage (CLASS_ERROR, SUB_ERROR_CRITICAL, Parent->Name, note.c_str());
}
