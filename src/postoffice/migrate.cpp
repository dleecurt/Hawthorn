// Moving the settings folder from ~/.postoffice to ~/.hawthorn (1.0).
//
// The program was called Neo-PostOffice before 1.0 and kept everything in
// ~/.postoffice. The first time Hawthorn starts for a user who has that
// folder and no ~/.hawthorn yet:
//
//   - ~/.postoffice is renamed to ~/.hawthorn (if ~/.postoffice is itself a
//     link to somewhere else, the link is renamed, so the mail stays where
//     it is);
//   - the settings (resource.rc and resource.rc.bak) are rewritten so that
//     the paths in them that point into ~/.postoffice point into
//     ~/.hawthorn (each mailbox's folder is kept there as a full path);
//   - ~/.postoffice is left as a link to .hawthorn, so an older version, a
//     script or a path typed elsewhere still finds everything.
//
// If the folder cannot be renamed, ~/.hawthorn is made a link to
// ~/.postoffice instead and everything stays where it was.
//
// GNU GPL version 3 or later, like the rest of Hawthorn.

#include "migrate.h"

#include <errno.h>
#include <fcntl.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>

#include <string>

namespace
{
	bool read_file (const std::string &path, std::string &text)
	{
		FILE *F = fopen (path.c_str (), "r");
		if (!F) return false;
		char buf[65536];
		size_t got;
		text.clear ();
		while ((got = fread (buf, 1, sizeof (buf), F)) > 0) text.append (buf, got);
		bool ok = !ferror (F);
		fclose (F);
		return ok;
	}

	// Replaces every "from" in the file by "to"; written to a new file that
	// then replaces the old one, with the old one's mode (0600 for the
	// settings, which hold passwords).
	bool rewrite_paths (const std::string &path, const std::string &from, const std::string &to, std::string &err)
	{
		struct stat st;
		if (lstat (path.c_str (), &st) != 0) return true;	// not there: nothing to do
		std::string text;
		if (!read_file (path, text))
		{
			err = "cannot read " + path + ": " + strerror (errno);
			return false;
		}
		size_t n = 0;
		for (size_t at = text.find (from); at != std::string::npos; at = text.find (from, at + to.size ()))
		{
			text.replace (at, from.size (), to);
			++n;
		}
		if (n == 0) return true;

		std::string tmp = path + ".migrate";
		int fd = open (tmp.c_str (), O_WRONLY | O_CREAT | O_TRUNC | O_CLOEXEC, st.st_mode & 07777);
		FILE *F = fd >= 0 ? fdopen (fd, "w") : NULL;
		if (!F)
		{
			if (fd >= 0) close (fd);
			err = "cannot write " + tmp + ": " + strerror (errno);
			return false;
		}
		bool ok = fwrite (text.data (), 1, text.size (), F) == text.size ();
		ok = fflush (F) == 0 && ok;
		ok = fsync (fileno (F)) == 0 && ok;
		ok = fclose (F) == 0 && ok;
		if (!ok || rename (tmp.c_str (), path.c_str ()) != 0)
		{
			err = "cannot replace " + path + ": " + strerror (errno);
			unlink (tmp.c_str ());
			return false;
		}
		return true;
	}
}

MigrateResult migrate_settings_dir (std::string &note)
{
	note.clear ();
	const char *home = getenv ("HOME");
	if (!home || !*home) return MIGRATE_NOTHING;

	std::string oldp = std::string (home) + "/.postoffice";
	std::string newp = std::string (home) + "/.hawthorn";
	struct stat st;

	// Already done, or a new user, or the user set ~/.hawthorn up himself.
	if (lstat (newp.c_str (), &st) == 0) return MIGRATE_NOTHING;
	// Nothing to move: no old folder (a link to a missing place counts as none).
	if (stat (oldp.c_str (), &st) != 0 || !S_ISDIR (st.st_mode)) return MIGRATE_NOTHING;

	if (rename (oldp.c_str (), newp.c_str ()) != 0)
	{
		// Leave everything where it is and use it through a link.
		int why = errno;
		if (symlink (".postoffice", newp.c_str ()) == 0)
		{
			note = "Hawthorn could not rename ~/.postoffice to ~/.hawthorn\n(" + std::string (strerror (why)) +
				   "), so ~/.hawthorn was made a link to ~/.postoffice.\nYour settings and mail are used where they are.";
			return MIGRATE_LINKED;
		}
		note = "Hawthorn could not move your settings from ~/.postoffice to ~/.hawthorn\n(" + std::string (strerror (why)) +
			   ") and could not link them either (" + strerror (errno) + ").\nRename ~/.postoffice to ~/.hawthorn yourself and start Hawthorn again.";
		return MIGRATE_FAILED;
	}

	// The old name keeps working for whatever still uses it.
	bool linked = symlink (".hawthorn", oldp.c_str ()) == 0;

	// Paths in the settings that point into the old folder.
	std::string err;
	bool ok = true;
	for (const char *f : { "/resource.rc", "/resource.rc.bak" })
		ok = rewrite_paths (newp + f, oldp + "/", newp + "/", err) && ok;

	note = "Neo-PostOffice is now called Hawthorn.\n\nYour settings and mail were moved from ~/.postoffice to ~/.hawthorn";
	note += linked ? ",\nand ~/.postoffice now points there." : ".";
	if (!ok)
		note += "\n\nSome paths in the settings could not be updated:\n" + err +
				(linked ? "\nThey still work through the ~/.postoffice link." : "");
	return MIGRATE_MOVED;
}
