// The setup wizard, shown on the first start (no ~/.hawthorn/resource.rc).
//
// Pages: welcome; identity and signature; incoming mailbox (POP3 or IMAP4);
// outgoing mail (built-in SMTP client or the system's mail program); a CA
// certificate for servers with a certificate from a private CA; mailbox
// options. (0.7.3 also asked for an "autoconfig URL", which nothing used,
// and never asked how to send mail.)

#include <time.h>
#include "semaphore.h"
#include "helpdesk.h"
#include "var.h"
#include "mailbox.h"
#include "encode.h"
#include "certstore.h"
#include "maccheck.h"
#include <FL/fl_ask.H>
#include <string.h>
#include <string>
#include <vector>

extern Var PREFERENCES;
extern const char *single_file_request (void);

int WIZARDRUNNING;
int CURRENTGROUP;

#define LASTPAGE 6

void show_field (Fl_Group *);

static const char *tree (const char *path)
{
	return PREFERENCES.Get_char_tree (path);
}

// The encryption choices show the port that goes with them.
static void label_incoming_security (void)
{
	bool imap = ch_wiz_servertype->value () == 1;
	Fl_Menu_Item *m = (Fl_Menu_Item *) ch_wiz_insec->menu ();
	m[0].label (imap ? "TLS (port 993)" : "TLS (port 995)");
	m[1].label (imap ? "STARTTLS (port 143)" : "STARTTLS (port 110)");
	ch_wiz_insec->redraw ();
}

void start_wizard (void)
{
	Fl_Window *w = make_wizard();
	w->position ((Fl::w()-w->w())/2,(Fl::h()-w->h())/2);
	// Closing the window counts as Finish (it used to leave the program
	// waiting for a wizard nobody could see).
	w->callback ([](Fl_Widget *, void *) { cb_wiz_finish (NULL, NULL); });

	ch_wiz_servertype->value (0);
	ch_wiz_insec->value (0);
	ch_wiz_sendwith->value (0);
	ch_wiz_outsec->value (0);
	PREFERENCES.Set_char_tree ("tmp/servertype", "pop3");
	PREFERENCES.Set_char_tree ("tmp/insecurity", "tls");
	PREFERENCES.Set_char_tree ("tmp/delivery", "smtp");
	PREFERENCES.Set_char_tree ("postoffice/identities/001/smtp_security", "tls");
#ifndef PO_HAVE_LIBETPAN
	mi_wiz_imap4->hide ();		// built without IMAP4
#endif
	label_incoming_security ();
	w->show();

	WIZARDRUNNING = 1;
	CURRENTGROUP = 1;
	show_field (gr_wiz01);

	while (WIZARDRUNNING) Fl::wait (1.0);

	bool imap = strcmp (tree ("tmp/servertype"), "imap4") == 0;
	const char *insec = strcmp (tree ("tmp/insecurity"), "starttls") == 0 ? "starttls" : "tls";
	if (strlen (tree ("postoffice/mailboxes/Personal/host")) && imap)
	{
		// IMAP4: the server's folders appear by themselves on the first
		// check, so no local folders or filters are made.
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/protocol","imap4");
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/security",insec);
		if (atoi (tree ("tmp/autocheck")))
			PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/interval","300");
	}
	else if (strlen (tree ("postoffice/mailboxes/Personal/host")))
	{
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/protocol","pop3");
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/security",insec);
		PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/folders/Inbox/filters","7,subs,accept,0,Inbox");
		if (atoi (tree ("tmp/listfolder")))
			// Mail from a mailing list carries a List-Id header ("Name
			// <list.example.org>", RFC 2919). (0.7.3 looked for "owner-" in
			// Sender, which only old Majordomo lists set.)
			PREFERENCES.Set_char_tree("postoffice/mailboxes/Personal/folders/Lists/filters","7,subs,accept,0,Lists,List-Id,subs,accept,0,<");
		if (atoi (tree ("tmp/bouncefolder")))
			// Bounces come from MAILER-DAEMON or postmaster, in any case.
			// (0.7.3 looked for a lowercase "mailer-daemon" in Sender.)
			PREFERENCES.Set_char_tree("postoffice/mailboxes/Personal/folders/Bounces/filters","7,subs,accept,0,Bounces,From,case,accept,0,mailer-daemon,From,case,accept,0,postmaster");
		if (atoi (tree ("tmp/autocheck")))
			PREFERENCES.Set_char_tree ("postoffice/mailboxes/Personal/interval","300");
	}
	else
	{
		PREFERENCES.Get_collection ("postoffice")->Get_collection ("mailboxes")->
					Delete ("Personal");
	}
	PREFERENCES.Set_char_tree ("postoffice/network/smtp","smtp");
	// Hawthorn's SMTP client with the server given, or the system's mail
	// program (/usr/sbin/sendmail).
	bool smtp = strcmp (tree ("tmp/delivery"), "smtp") == 0 &&
				*tree ("postoffice/identities/001/smtp_host");
	PREFERENCES.Set_char_tree ("postoffice/network/delivery", smtp ? "smtp" : "sendmail");
	if (!smtp)
	{
		Var *id = PREFERENCES.Get_collection ("postoffice")->Get_collection ("identities")->Get_collection ("001");
		for (const char *k : {"smtp_host", "smtp_user", "smtp_pass", "smtp_security"})
			id->Delete (k);
	}
	PREFERENCES.Set_char_tree ("postoffice/identities/001/shortname","Default Identity");
	// The wizard's answers that are not settings (0.7.3 saved them).
	PREFERENCES.Delete ("tmp");
}

void cb_wiz_data (Fl_Input *i, void *data)
{
	char *str = (char *) data;
	PREFERENCES.Set_char_tree (str, (char *) i->value());
}

// Stored as Config stores it (line breaks escaped by encode_mysql).
void cb_wiz_signature (Fl_Input *i, void */*data*/)
{
	std::string text = i->value ();
	char *enc = encode_mysql ((char *) text.c_str ());
	PREFERENCES.Set_char_tree ("postoffice/identities/001/signature", enc);
	delete[] enc;
}

void cb_wiz_servertype (Fl_Choice *c, void */*data*/)
{
	PREFERENCES.Set_char_tree ("tmp/servertype", c->value () == 1 ? "imap4" : "pop3");
	label_incoming_security ();
}

void cb_wiz_insec (Fl_Choice *c, void */*data*/)
{
	PREFERENCES.Set_char_tree ("tmp/insecurity", c->value () == 1 ? "starttls" : "tls");
}

void cb_wiz_sendwith (Fl_Choice *c, void */*data*/)
{
	bool smtp = c->value () == 0;
	PREFERENCES.Set_char_tree ("tmp/delivery", smtp ? "smtp" : "sendmail");
	if (smtp) gr_wiz_smtp->activate (); else gr_wiz_smtp->deactivate ();
}

void cb_wiz_outsec (Fl_Choice *c, void */*data*/)
{
	PREFERENCES.Set_char_tree ("postoffice/identities/001/smtp_security", c->value () == 1 ? "starttls" : "tls");
}

// The certificate goes into the store at once, as Config -> Certificates
// does; what was added is shown under the button.
void cb_wiz_ca (Fl_Button */*b*/, void */*data*/)
{
	const char *path = single_file_request ();
	if (!path || !*path) return;
	std::vector<certstore::Info> added, already, skipped;
	std::string err;
	bool ok = certstore::Import (path, added, already, skipped, err);
	std::string msg;
	for (const certstore::Info &I : added)
		msg += "Added: " + I.Name + (I.Expired ? " (expired: it makes no server trusted)" : "") + "\n";
	for (const certstore::Info &I : already)
		msg += "Already trusted: " + I.Name + "\n";
	for (const certstore::Info &I : skipped)
		msg += "Not added: " + I.Name + " is a server's certificate, not a CA. Choose the CA that issued it.\n";
	if (!ok) msg += "Cannot add this file: " + err + "\n";
	const char *base = strrchr (path, '/');
	out_wiz_ca->value (base ? base + 1 : path);
	bx_wiz_ca->copy_label (msg.c_str ());
	bx_wiz_ca->redraw ();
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
	gr_wiz05->hide();
	gr_wiz06->hide();
	gr->show();
}

// The options page: what applies to the mailbox set up on page 3.
static void options_for_mailbox (void)
{
	bool server = *in_wiz_host->value ();
	bool imap = ch_wiz_servertype->value () == 1;
	if (server) ck_wiz_autocheck->activate (); else ck_wiz_autocheck->deactivate ();
	if (server && !imap) { ck_wiz_lists->activate (); ck_wiz_bounces->activate (); }
	else { ck_wiz_lists->deactivate (); ck_wiz_bounces->deactivate (); }
	bx_wiz_optnote->label (!server ? "No incoming mailbox was set up, so these do not apply. Mailboxes can be added later in Config." :
						   imap ? "With IMAP4 the server's own folders are used, so the two folder options do not apply." : "");
	gr_wiz06->redraw ();
}

static void show_page (int n)
{
	switch (n)
	{
		case 1: show_field (gr_wiz01); break;
		case 2: show_field (gr_wiz02); break;
		case 3: show_field (gr_wiz03); break;
		case 4: show_field (gr_wiz04); break;
		case 5: show_field (gr_wiz05); break;
		case 6: show_field (gr_wiz06); break;
	}
}

// The SMTP login is usually the same as the incoming one: filled in when
// the outgoing page is first shown, if still empty.
static void fill_smtp_login (void)
{
	if (!*in_wiz_smtpuser->value () && *in_wiz_user->value ())
	{
		in_wiz_smtpuser->value (in_wiz_user->value ());
		PREFERENCES.Set_char_tree ("postoffice/identities/001/smtp_user", in_wiz_user->value ());
	}
	if (!*in_wiz_smtppass->value () && *in_wiz_pass->value ())
	{
		in_wiz_smtppass->value (in_wiz_pass->value ());
		PREFERENCES.Set_char_tree ("postoffice/identities/001/smtp_pass", in_wiz_pass->value ());
	}
}

void cb_wiz_next (Fl_Button */*b*/, void */*d*/)
{
	if (CURRENTGROUP == 2)
	{
		// Name and address go on every message sent.
		if (!*in_wiz_name->value () || !strchr (in_wiz_email->value (), '@'))
		{
			fl_alert ("Please fill in your name and\nyour email address (name@example.org).");
			(!*in_wiz_name->value () ? in_wiz_name : in_wiz_email)->take_focus ();
			return;
		}
	}
	if (CURRENTGROUP == 4 && ch_wiz_sendwith->value () == 0 && !*in_wiz_smtphost->value ())
	{
		fl_alert ("Please give the SMTP server,\nor choose this computer's mail program.");
		in_wiz_smtphost->take_focus ();
		return;
	}
	if (CURRENTGROUP < LASTPAGE)
	{
		++CURRENTGROUP;
		show_page (CURRENTGROUP);
		if (CURRENTGROUP == 4) fill_smtp_login ();
		if (CURRENTGROUP == 6) options_for_mailbox ();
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
		show_page (CURRENTGROUP);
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
