#include <time.h>
#include "semaphore.h"
#include "helpdesk.h"
#include "var.h"
#include "mailbox.h"
#include <string.h>

extern Var PREFERENCES;

int WIZARDRUNNING;
int CURRENTGROUP;

// Welcome, identity, incoming mailbox (POP3 or IMAP4), mailbox options.
// (0.7.3 also asked for an "autoconfig URL", which nothing ever used.)
#define LASTPAGE 4

void show_field (Fl_Group *);

void start_wizard (void)
{
	Fl_Window *w = make_wizard();
	w->position ((Fl::w()-w->w())/2,(Fl::h()-w->h())/2);
	w->show();

	ch_wiz_servertype->value (0);
	PREFERENCES.Set_char_tree ("tmp/servertype", "pop3");
#ifndef PO_HAVE_LIBETPAN
	mi_wiz_imap4->hide ();		// built without IMAP4
#endif

	WIZARDRUNNING = 1;
	CURRENTGROUP = 1;
	show_field (gr_wiz01);

	while (WIZARDRUNNING) Fl::wait (1.0);
	
	bool imap = strcmp (PREFERENCES.Get_char_tree ("tmp/servertype"), "imap4") == 0;
	if (strlen (PREFERENCES.Get_char_tree ("postoffice/mailboxes/Personal/host")) && imap)
	{
		// IMAP4: the server's folders appear by themselves on the first
		// check, so no local folders or filters are made.
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/protocol","imap4");
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/security","tls");
		if (atoi (PREFERENCES.Get_char_tree ("tmp/autocheck")))
			PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/interval","300");
	}
	else if (strlen (PREFERENCES.Get_char_tree ("postoffice/mailboxes/Personal/host")))
	{
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/protocol","pop3");
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/security","tls");
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/folders/Inbox/filters","7,subs,accept,0,Inbox");
		if (atoi (PREFERENCES.Get_char_tree ("tmp/listfolder")))
			PREFERENCES.Set_char_tree("postoffice/mailboxes/Personal/folders/Lists/filters","7,subs,accept,0,Lists,Sender,subs,accept,0,owner-");
		if (atoi (PREFERENCES.Get_char_tree ("tmp/bouncefolder")))
			PREFERENCES.Set_char_tree("postoffice/mailboxes/Personal/folders/Bounces/filters","7,subs,accept,0,Bounces,Sender,subs,accept,0,mailer-daemon");
		if (atoi (PREFERENCES.Get_char_tree ("tmp/autocheck")))
			PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/interval","300");
	}
	else
	{
		PREFERENCES.Get_collection ("postoffice")->Get_collection ("mailboxes")->
					Delete ("Personal");
	}
	PREFERENCES.Set_char_tree ("postoffice/network/smtp","smtp");
	// New setups send through the system's MTA (/usr/sbin/sendmail).
	PREFERENCES.Set_char_tree ("postoffice/network/delivery","sendmail");
	PREFERENCES.Set_char_tree ("postoffice/identities/001/shortname","Default Identity");
	// The wizard's answers that are not settings (0.7.3 saved them).
	PREFERENCES.Delete ("tmp");
}

void cb_wiz_servertype (Fl_Choice *c, void */*data*/)
{
	PREFERENCES.Set_char_tree ("tmp/servertype", c->value () == 1 ? "imap4" : "pop3");
}

void cb_wiz_data (Fl_Input *i, void *data)
{
	char *str = (char *) data;
	PREFERENCES.Set_char_tree (str, (char *) i->value());
}

void cb_wiz_check (Fl_MacCheck_Button *b, void *data)
{
	char tmp[16];
	char *str = (char *) data;
	snprintf (tmp, sizeof (tmp), "%i", b->value());
	PREFERENCES.Set_char_tree (str, tmp);
}

void show_field (Fl_Group *gr)
{
	gr_wiz01->hide();
	gr_wiz02->hide();
	gr_wiz03->hide();
	gr_wiz04->hide();
	gr->show();
}

void cb_wiz_next (Fl_Button */*b*/, void */*d*/)
{
	if (CURRENTGROUP < LASTPAGE)
	{
		++CURRENTGROUP;
		switch (CURRENTGROUP)
		{
			case 1: show_field (gr_wiz01); break;
			case 2: show_field (gr_wiz02); break;
			case 3: show_field (gr_wiz03); break;
			case 4: show_field (gr_wiz04); break;
		}
		if (CURRENTGROUP==2) bt_wiz_prev->activate();
		if (CURRENTGROUP==LASTPAGE)
		{
			bt_wiz_next->deactivate();
			bt_wiz_finish->activate();
		}
	}
	
}

void cb_wiz_prev (Fl_Button */*b*/, void */*d*/)
{
	if (CURRENTGROUP > 1)
	{
		--CURRENTGROUP;
		switch (CURRENTGROUP)
		{
			case 1: show_field (gr_wiz01); break;
			case 2: show_field (gr_wiz02); break;
			case 3: show_field (gr_wiz03); break;
			case 4: show_field (gr_wiz04); break;
		}
		if (CURRENTGROUP==LASTPAGE-1)
		{
			bt_wiz_next->activate();
			bt_wiz_finish->deactivate();
		}
		if (CURRENTGROUP==1) bt_wiz_prev->deactivate();
	}
	
}

void cb_wiz_finish (Fl_Button */*b*/, void */*d*/)
{
	WIZARDRUNNING = 0;
	win_wizard->hide();
}
