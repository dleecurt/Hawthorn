#ifndef _MIGRATE_H
#define _MIGRATE_H 1

// Moving the settings folder from ~/.postoffice (Neo-PostOffice) to
// ~/.hawthorn, the first time Hawthorn runs. See migrate.cpp.

#include <string>

enum MigrateResult
{
	MIGRATE_NOTHING,	// nothing to move (new user, or already moved)
	MIGRATE_MOVED,		// moved; note says so
	MIGRATE_LINKED,		// could not move; ~/.hawthorn links to ~/.postoffice
	MIGRATE_FAILED		// neither worked; note says what to do
};

// note gets a message for the user (empty for MIGRATE_NOTHING).
MigrateResult migrate_settings_dir (std::string &note);

#endif
