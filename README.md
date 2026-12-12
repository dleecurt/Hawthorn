# Hawthorn

Hawthorn is a modernized PostOffice, the X11 mail client (it also
read Usenet news; that support has been removed) written in C++ by **Pim van Riezen** (Mad Science Labs, Rotterdam) in
1999–2000. It is based on the PostOffice 0.7.3 source release, which is
preserved unchanged in
[dleecurt/postoffice](https://github.com/dleecurt/postoffice).

Until 1.0 the project was called **Neo-PostOffice** (see *The name*
below).

The modernization builds against the current FLTK 1.4 toolkit with CMake,
compiles without warnings, and fixes bugs found along the way. The user
interface and behavior are intentionally kept close to the original.

Hawthorn runs on Linux and the BSDs. The code for other systems
(IRIX, Solaris, SunOS, Windows) has been removed.

## Features

- POP3 over TLS or STARTTLS, IMAP4 (with libetpan: push with IDLE,
  flags, moves and folders on the server; see below), or a fetch command (getmail, fetchmail, mbsync)
  run before each check of a local mailbox; outgoing mail is queued in the
  outbox and handed to the system's MTA, to msmtp or to the built-in SMTP
  client
- Local mbox files, Maildir (with Maildir++ folders) and MH folders
  (nmh) as mailboxes; read state, flags, moves and deletions are shared
  with other programs
- Mail storage in GDBM files or, per mailbox, in PostgreSQL
- Filter rules that sort incoming mail into folders
- HTML-only messages shown as readable text (no remote content loaded)
- Inline display of JPEG attachments, clickable links; saving and
  opening received attachments, sending attachments
- Multiple message views, composer with quoting, lines wrapped at 72
  characters and sent as format=flowed
- Redirect (resend a message unchanged), printing through lpr (CUPS or
  the BSD print spooler), Refilter
- Search in a folder or a whole mailbox (on the server for IMAP), with
  the hits in a "Search results" folder
- An address book with full names, Add Sender, and addresses completed
  while you type

## Building and installing

Hawthorn is officially supported on **Debian 13**, **Ubuntu 26.04 LTS**,
**FreeBSD 15**, **NetBSD 11** and **OpenBSD 8.0**. Every push is built on
all five by GitHub Actions (`.github/workflows/ci.yml`), and the steps
below are the ones those builds run. Debian 12, for 32-bit PCs that Debian
13 no longer supports, has its own steps; see
[Debian 12](#debian-12-bookworm-including-32-bit-pcs). Other Linux
distributions work too; see
[Other Linux distributions](#other-linux-distributions).

Release tarballs (`hawthorn-X.Y.Z.tar.gz`, with a SHA-256 checksum) are on
the [Releases](https://github.com/dleecurt/Hawthorn/releases) page. To
build from one, unpack it and run the same commands from its folder
instead of cloning:

    tar xzf hawthorn-X.Y.Z.tar.gz && cd hawthorn-X.Y.Z

### What it needs

| Needed | Version | For |
|---|---|---|
| C++ compiler | C++17 (GCC 8+, Clang 7+) | |
| CMake | 3.16 or newer | building |
| pkg-config | any | finding libetpan |
| FLTK | **1.4** or newer, with its image library | the user interface |
| X11 | libX11 and libXext | the display |
| GDBM | any recent | the local copy of mail and the settings |
| OpenSSL | 1.1 or newer (or LibreSSL) | TLS to mail servers |
| iconv | in the C library, or GNU libiconv | character sets |
| libetpan | 1.9 or newer, optional | IMAP4 |
| libpq | any, optional | storing mail in PostgreSQL |

FLTK 1.4 is the one that often needs care: FreeBSD's and OpenBSD's
packages, and older Linux releases such as Debian 12 and Ubuntu 24.04,
still have FLTK 1.3. Those instructions build FLTK 1.4 from source first, into a folder of
its own (see [Building FLTK 1.4 from source](#building-fltk-14-from-source)).

### Debian 13 (trixie)

    sudo apt install build-essential cmake pkg-config git \
        libfltk1.4-dev libgdbm-dev libx11-dev libxext-dev libssl-dev \
        libetpan-dev libpq-dev
    git clone https://github.com/dleecurt/Hawthorn.git
    cd Hawthorn
    cmake -S . -B build
    cmake --build build -j"$(nproc)"
    ./build/hawthorn

Leave out `libpq-dev` if you don't want PostgreSQL storage, or
`libetpan-dev` to build without IMAP4.

### Ubuntu 26.04 LTS

The packages and commands are the same as for Debian 13 (they are in
Ubuntu's `universe` component, which is on by default):

    sudo apt install build-essential cmake pkg-config git \
        libfltk1.4-dev libgdbm-dev libx11-dev libxext-dev libssl-dev \
        libetpan-dev libpq-dev
    git clone https://github.com/dleecurt/Hawthorn.git
    cd Hawthorn
    cmake -S . -B build
    cmake --build build -j"$(nproc)"
    ./build/hawthorn

Ubuntu 25.10 has FLTK 1.4 as well. Ubuntu 24.04 LTS and older have only
FLTK 1.3: there, build FLTK 1.4 from source and follow
[Other Linux distributions](#other-linux-distributions).

### Debian 12 (bookworm), including 32-bit PCs

Debian 13 no longer supports 32-bit PCs (i386/i686), so on that hardware
Debian 12 is the release to use. Debian 12 only packages FLTK 1.3, so
FLTK 1.4 is built from source first. These steps are the same on 32-bit
and 64-bit Debian 12. Debian 12 is not built by Hawthorn's CI.

1. **Install the build tools and libraries**, including what FLTK 1.4
   needs to build:

        sudo apt install build-essential cmake pkg-config git \
            libgdbm-dev libx11-dev libxext-dev libssl-dev \
            libetpan-dev libpq-dev \
            libxft-dev libxrender-dev libxcursor-dev libxinerama-dev \
            libxfixes-dev libfontconfig-dev libpng-dev libjpeg-dev zlib1g-dev

   Leave out `libpq-dev` if you don't want PostgreSQL storage, or
   `libetpan-dev` to build without IMAP4. Don't install
   `libfltk1.3-dev`: Hawthorn doesn't use it, and it is easy to build
   against FLTK 1.3 by mistake.

2. **Build FLTK 1.4** into `/usr/local/fltk14`, as in
   [Building FLTK 1.4 from source](#building-fltk-14-from-source). Don't
   leave out the `sudo cmake --install build` step: that is what puts
   FLTK's headers and `fltk-config` in `/usr/local/fltk14`. Check it with:

        /usr/local/fltk14/bin/fltk-config --version

   which should print 1.4.x.

3. **Build Hawthorn**, telling it where FLTK 1.4 is. Without
   `-DFLTK_CONFIG`, CMake can't find the self-built FLTK: it stops
   because no FLTK is found, or finds FLTK 1.3 and says so.

        git clone https://github.com/dleecurt/Hawthorn.git
        cd Hawthorn
        cmake -S . -B build -DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config
        cmake --build build -j"$(nproc)"
        ./build/hawthorn

   If you ran `cmake` without `-DFLTK_CONFIG` first, start again from a
   new build folder (`rm -rf build`). Keep `/usr/local/fltk14` installed:
   Hawthorn loads FLTK's libraries from there.

### FreeBSD 15

FreeBSD's `fltk` package is FLTK 1.3, so FLTK 1.4 is built first. As root:

    pkg install cmake pkgconf git gdbm libetpan \
        libX11 libXext libXft libXrender libXcursor libXinerama libXfixes \
        fontconfig png jpeg-turbo

Then, as yourself, build FLTK 1.4 into `/usr/local/fltk14` (the
`cmake --install` step as root) as in
[Building FLTK 1.4 from source](#building-fltk-14-from-source), and
Hawthorn:

    git clone https://github.com/dleecurt/Hawthorn.git
    cd Hawthorn
    cmake -S . -B build -DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config
    cmake --build build -j"$(sysctl -n hw.ncpu)"
    ./build/hawthorn

OpenSSL and iconv come with the base system; for PostgreSQL storage, also
install the client package (`pkg search postgresql | grep client`). Keep
`/usr/local/fltk14`: Hawthorn loads FLTK's libraries from there.

**If FLTK 1.3 is installed too.** Check with `pkg info fltk`. Its headers
are in `/usr/local/include/FL`, the same folder as gdbm's and libetpan's
headers, and building FLTK 1.4 or Hawthorn can pick them up in place of
FLTK 1.4's. FLTK 1.4's own build then fails with many compile errors that
do not say why. Hawthorn's build checks for this and stops with a message
naming the folder it found. The fix is to remove FLTK 1.3 if nothing else
needs it (`pkg info -r fltk` lists what does):

    pkg delete fltk

then build FLTK 1.4 and Hawthorn again, each from a new build folder.

### NetBSD 11

pkgsrc has FLTK 1.4. Hawthorn needs the X11 sets `xbase` and `xcomp`; if
`/usr/X11R7/include/X11/Xlib.h` is missing, add them (as root):

    sets="https://cdn.netbsd.org/pub/NetBSD/NetBSD-$(uname -r)/$(uname -m)/binary/sets"
    for set in xbase xcomp; do
      ftp -o - "$sets/$set.tar.xz" | xz -dc | tar -xpf - -C /
    done

Then, as root:

    pkg_info -e pkgin >/dev/null || pkg_add pkgin
    pkgin update
    pkgin install cmake pkgconf gdbm libetpan fltk png git-base

and as yourself:

    git clone https://github.com/dleecurt/Hawthorn.git
    cd Hawthorn
    export PATH=/usr/pkg/bin:/usr/pkg/sbin:$PATH
    cmake -S . -B build "-DCMAKE_PREFIX_PATH=/usr/pkg;/usr/X11R7"
    cmake --build build -j"$(sysctl -n hw.ncpu)"
    ./build/hawthorn

OpenSSL and iconv come with the base system; for PostgreSQL storage, also
install the client package (`pkgin search postgresql | grep client`).

The linker prints warnings that `libfontconfig` and `libfreetype` "may
conflict": pkgsrc's FLTK and cairo packages are built against a mix of
NetBSD's own copies of those libraries (in `/usr/X11R7`) and pkgsrc's.
Every program that uses pkgsrc's FLTK gets them; they are not a problem
with Hawthorn, and the program works.

### OpenBSD 8.0

OpenBSD's `fltk` package is FLTK 1.3, so FLTK 1.4 is built first. The X
sets (selected by default when installing) must be there; they include
the X11 headers. As root:

    pkg_add cmake git gdbm libetpan libiconv png jpeg

Don't install the `fltk` package (remove it with `pkg_delete fltk` if it
is installed): FLTK 1.4 does not build while FLTK 1.3's headers are in
`/usr/local/include`. Then, as yourself, build FLTK 1.4 into
`/usr/local/fltk14` (the `cmake --install` step as root) as in
[Building FLTK 1.4 from source](#building-fltk-14-from-source), and
Hawthorn:

    git clone https://github.com/dleecurt/Hawthorn.git
    cd Hawthorn
    cmake -S . -B build -DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config \
          "-DCMAKE_PREFIX_PATH=/usr/local;/usr/X11R6"
    cmake --build build -j"$(sysctl -n hw.ncpuonline)"
    ./build/hawthorn

TLS uses LibreSSL from the base system. For PostgreSQL storage, also
`pkg_add postgresql-client`. If a compile stops with "out of memory",
raise the limit with `ulimit -d unlimited` (or put your user in the
`staff` login class). Use `doas` (after adding a rule to
`/etc/doas.conf`) or a root shell for the steps that need root.

OpenBSD's linker prints advice such as "sprintf() is often misused" or
"strcpy() is almost always misused" for code that uses those functions
(some of it inherited from PostOffice 0.7.3, some inside FLTK). These are
notes, not errors; the program is built and works. OpenBSD 7.9 should
build the same way.

### Other Linux distributions

Any Linux distribution with the libraries in [What it needs](#what-it-needs)
can build Hawthorn; these steps are the general route.

1. **Install the build tools and libraries** from your distribution's
   packages: a C++ compiler, CMake, pkg-config and git, and the
   development packages (the ones with the headers) of GDBM, libX11,
   libXext, OpenSSL and, if you want them, libetpan and libpq. Their
   names differ between distributions: Debian-style systems end them in
   `-dev` (`libgdbm-dev`), Fedora- and openSUSE-style systems in
   `-devel` (`gdbm-devel`), and Arch-style systems ship the headers in
   the main package (`gdbm`). Your package manager's search finds them.
2. **Check the FLTK version.** If the distribution has an FLTK **1.4**
   development package, install it and go to step 4. If it only has
   FLTK 1.3, or none, go on to step 3.
3. **Build FLTK 1.4 from source**, as in
   [Building FLTK 1.4 from source](#building-fltk-14-from-source). It
   needs the development packages of libXft, libXrender, libXcursor,
   libXinerama, libXfixes, fontconfig, libpng and libjpeg first.
4. **Build Hawthorn:**

        git clone https://github.com/dleecurt/Hawthorn.git
        cd Hawthorn
        cmake -S . -B build
        cmake --build build -j"$(nproc)"
        ./build/hawthorn

   With a self-built FLTK, add
   `-DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config` to the first
   `cmake` line.

If CMake can't find a library, it says which; install that package's
development files, or pass `-DCMAKE_PREFIX_PATH=/its/prefix` if it lives
somewhere unusual. Reports of what worked (or didn't) on other
distributions are welcome as
[issues](https://github.com/dleecurt/Hawthorn/issues).

### Building FLTK 1.4 from source

FLTK goes into a folder of its own, `/usr/local/fltk14`, so it can't clash
with any FLTK package. Wayland and OpenGL are left out: Hawthorn only
uses X11.

    git clone --depth 1 --branch release-1.4.5 https://github.com/fltk/fltk.git
    cd fltk
    cmake -S . -B build -DCMAKE_BUILD_TYPE=Release \
          -DCMAKE_INSTALL_PREFIX=/usr/local/fltk14 \
          -DFLTK_BACKEND_WAYLAND=OFF -DFLTK_BUILD_GL=OFF \
          -DFLTK_BUILD_TEST=OFF -DFLTK_BUILD_EXAMPLES=OFF \
          -DFLTK_BUILD_FLUID=OFF -DFLTK_BUILD_FLTK_OPTIONS=OFF
    cmake --build build -j4
    sudo cmake --install build

Then point Hawthorn's build at it with
`-DFLTK_CONFIG=/usr/local/fltk14/bin/fltk-config`. Hawthorn records where
FLTK's libraries are, so it starts without `LD_LIBRARY_PATH`; leave
`/usr/local/fltk14` installed. To move to a newer FLTK 1.4.x, change the
`--branch` tag, rebuild and reinstall FLTK, then rebuild Hawthorn.

### Installing

On every system, from the Hawthorn folder (as root, or with `sudo` or
`doas`):

    cmake --install build

The default prefix is `/usr/local`; choose another with
`-DCMAKE_INSTALL_PREFIX=...` on the first `cmake` line (on NetBSD, not
`/usr/pkg`, which belongs to pkgsrc). That installs:

| File | What |
|------|------|
| `bin/hawthorn` | the program (`hawthorn --help`, `--version`) |
| `bin/postoffice` | a link to `hawthorn`, for the old name |
| `share/man/man1/hawthorn.1` | the manual page (`man hawthorn`; `postoffice.1` links to it) |
| `share/applications/hawthorn.desktop` | the desktop menu entry (Network / Email) |
| `share/icons/hicolor/*/apps/hawthorn.*` | the icon, SVG and 16 to 256 pixel PNGs |
| `share/doc/hawthorn/` | this README, the licence and `docs/` |

For packages, stage the files with `DESTDIR=/tmp/pkg cmake --install
build`.

If `man hawthorn` finds nothing on a BSD, its `man.conf` may not list
`/usr/local/share/man`; use `man -M /usr/local/share/man hawthorn`. Desktop
menus read the menu entry from `share/applications` under one of the
folders in `XDG_DATA_DIRS`; window managers without menus (twm, ctwm,
fvwm) don't use it, so start `hawthorn` from a terminal or their own menu.

Upgrading from Neo-PostOffice (0.9.5 or older): installing removes its old
menu entry, icons and docs, and the first start moves `~/.postoffice` to
`~/.hawthorn` (see [The name](#the-name)).

### Uninstalling

From the same build directory (as root, or with `sudo` or `doas`):

    cmake --build build --target uninstall

It removes every file listed in `build/install_manifest.txt`, which the
install wrote, and the documentation folder; add `DESTDIR=...` if the
install used it. Your settings and mail in `~/.hawthorn` are kept; remove
that folder too to take everything away. If the build directory is gone,
build and install again with the same prefix, then uninstall.

### Build options

| Option | Default | Meaning |
|---|---|---|
| `WITH_POSTGRESQL` | `AUTO` | PostgreSQL mail storage (needs libpq). `AUTO` uses it when libpq is found |
| `WITH_LIBETPAN` | `AUTO` | IMAP4 support (needs libetpan). Without it, IMAP4 mailboxes keep their settings and show a note |
| `PO_WARNINGS` | `ON` | Compile with `-Wall -Wextra` |
| `FLTK_CONFIG` | found on `PATH` | The `fltk-config` of the FLTK to use |

FLTK is found through `fltk-config` or, if that is not installed, FLTK's
CMake package. (Debian 13's FLTK CMake package is broken, which is why
`fltk-config` comes first.)

### Debug build with sanitizers

    cmake -S . -B build-asan -DCMAKE_BUILD_TYPE=Debug \
          -DCMAKE_CXX_FLAGS="-fsanitize=address,undefined -fno-omit-frame-pointer" \
          -DCMAKE_EXE_LINKER_FLAGS="-fsanitize=address,undefined"
    cmake --build build-asan -j$(nproc)
    ASAN_OPTIONS=detect_leaks=0 ./build-asan/hawthorn

Leak detection is off because the original code does not free everything
at exit.

### Changing the icon

The icon is drawn in `data/hawthorn.svg` (and the setup wizard's banner in
`data/banner.svg`); after changing them, run `data/make-icon-header.sh` to
render the PNGs, the built-in window icon and the banner again.

## Using it

On first start a wizard sets up what is needed to receive and send mail:
your name, e-mail address and signature; the server you receive mail from
(POP3 or IMAP4, with TLS or STARTTLS); how mail is sent (Hawthorn's SMTP
client with your provider's server, or this computer's mail program); and,
if your servers use a certificate from a private CA, that CA's certificate.
Everything can be changed later in Config. Settings live in
`~/.hawthorn/resource.rc`. Remove or rename `~/.hawthorn` to start
over.

Settings are saved a moment after anything changes: Config, the address
book, folders that a check adds or removes, the main window's size and
place. The file is written to `resource.rc.tmp` and then renamed, so a
crash or a full disk never leaves half a settings file. If it cannot be
written, you are told once, and it is tried again with the next change.

## POP3 mailboxes

Config → Mailboxes → *POP3 Account* collects mail from a POP3 server:

- **Encryption**: *TLS* (port 995, the default for new mailboxes),
  or *STARTTLS* (port 110, then encrypted; if the server cannot, nothing
  is sent and an error says so). There is no unencrypted choice: the
  password would be sent in the clear. *Port* overrides the usual port.
  Mailboxes set up before this option existed, or set to *None* in older
  versions, use STARTTLS.
- **Certificates** are always checked against the system's certificate
  authorities, Hawthorn's own store (see *Certificates* below) and
  the host name. *CA file* adds a PEM file with a CA for this mailbox
  only. There is no way to accept an unchecked certificate.
- **Password**: the *Password* field, or a *Password command* whose
  first line of output is the password, for example
  `pass show mail/pop` or `secret-tool lookup service pop3 user me`;
  then nothing secret is kept in the settings. The settings file
  (`~/.hawthorn/resource.rc`) is now private to you (mode 600).
- **Collection method**: headers only (the text is fetched when you open
  a message), complete messages, or complete messages deleted from the
  server afterwards. Deleting from the server happens only after the
  messages are safely stored. Deleting a message here also deletes it on
  the server (unless the mailbox is write-protected); *File → Expire*
  removes messages left on the server after the days set below the
  collection method.

Each check is one short session (log in, list, fetch, log out), so new
mail is always seen and the server mailbox is not kept locked. Every
message is fetched once: `uidl.dat` in the mailbox directory remembers
which ones were. Errors (server down, refused login, untrusted
certificate) are shown once, not at every automatic check.

## Certificates

Every TLS connection (POP3, IMAP, and SMTP once the new client is in)
trusts the system's certificate authorities plus Hawthorn's own
store, kept in `~/.hawthorn/certs` (one PEM file per certificate,
named after its SHA-256 fingerprint). Use it for a local or company CA:

- **Config → Certificates → Add...** takes a PEM file (one or more
  certificates) or a DER file. Each certificate is listed with its name,
  expiry date and type; selecting one shows its subject, issuer,
  validity and SHA-256 fingerprint. Compare the fingerprint with the
  one your CA's administrator gives you before relying on it.
- Only CA certificates (and a server's own self-signed certificate) are
  taken. A server certificate issued by a CA is refused: add the CA
  instead.
- **Remove** takes a certificate out. Changes apply from the next
  connection, without Save.
- A server whose certificate does not check out is always refused; the
  error says when adding a CA would help. There is no "trust this
  server anyway" button.

## IMAP4

A new IMAP4 client is being built on [libetpan](https://github.com/dinhvh/libetpan),
the library Claws Mail uses, in steps (see [docs/imap.md](docs/imap.md)).
All **six steps** are done: mail is read and pushed; read state, flags,
deletes and moves go to the server; folders are created, renamed,
deleted and subscribed to here.

What works now: an *IMAP4 Account* mailbox (Config → Mailboxes) connects
over TLS (port 993) or STARTTLS (port 143), never without encryption
(older *None* settings use STARTTLS); certificates are checked as for POP3
(system CAs, the certificate store and an optional CA file, and the host
name), with no way to
turn that off. It logs in with the password or the first line printed
by the password command, and shows the folders you subscribe to on the
server (and always the inbox) as its folders.

Reading: each check brings every folder up to date. The first check of a
folder fetches the headers of all its messages, newest first, so recent
mail shows up while older mail is still coming in; later checks fetch
only new messages, remove those deleted on the server, and skip folders
that have not changed. A message's text is fetched when you open it
(with a progress count for large ones), even in the middle of a check,
and kept here. **Stop** ends a check at once; the next check carries on
where it stopped. What is known of each folder is kept in `imap.dat` in
the mailbox's directory.

Read state and flags: opening a message marks it read on the server;
**Mark as unread**, **Flag / unflag** and sending a reply or forward
(answered, `$Forwarded`) change it there too, at once. When the server
cannot be reached the changes wait in `imap.dat` and are sent at the
start of the next check; until then they win over the server's. Changes
made elsewhere (webmail, a phone) show up at the next check: on servers
with CONDSTORE (Dovecot, Cyrus, Gmail, Fastmail and others) only what
changed is read, otherwise the flags of every message in the folder.

Deleting and moving: **Delete** moves a message to the server's Trash
folder (the one the server marks as Trash, else one called Trash,
Deleted Items and the like, else a new "Trash"); Delete in the Trash
removes it for good. **Move to folder** (or dragging onto a folder)
within the account moves it on the server; to or from another mailbox
it is copied and the original removed for good (not put in the Trash).
**Copy to folder** stores a copy on the server. Like flag changes, these
are sent at once and wait for the next check when the server cannot be
reached. Messages put into an IMAP mailbox from elsewhere wait in its
`spool` directory, safely on disk, until the server has them; one the
server refuses is kept there as `*.failed`.

Push: new mail in the Inbox (and flag changes and removals there) shows
at once, without waiting for the interval, on servers that offer IDLE.
The connection stays open on the Inbox while nothing else is going on;
other folders are brought up to date at the interval checks. Config →
Mailboxes → *New mail: Push new mail at once* turns it off. If the
connection is lost (the computer slept, the network changed, the server
restarted), it is made again quietly, after 10 seconds, then 30, 60, 120
and every 5 minutes; changes made meanwhile are sent when it is back.
You are told once if the server is still out of reach after 10 minutes.
With push on, checks on the interval that cannot connect are quiet in
the same way; a check you start says what is wrong at once.

Large folders: on servers with QRESYNC (Dovecot, Cyrus, mox, Fastmail)
a changed folder's removed messages come with its flag changes; on
others the messages of a folder are listed in full only when its count
shows that some were removed.

Folders: right-click an IMAP mailbox or folder in the folder tree, or
use the *Folder* menu. **New folder...** creates a folder on the server
and subscribes to it (`/` makes a subfolder, as in `Lists/2025`).
**Rename folder...** renames it and its subfolders, and their
subscriptions move along; their messages are fetched again under the new
name. **Delete folder...** says how many messages the folder and its
subfolders hold and, once confirmed, deletes them on the server for
good: they do not go to the Trash. The Inbox cannot be renamed or
deleted. **Subscriptions...** lists every folder on the server with a
tick box: ticked folders are shown here and checked; unticking one
removes it and its messages here only, not on the server.

The message list shows the newest 1024 messages of a folder, for every
mailbox type; Config → Style → *Message list* changes that (0 shows them
all, which makes a large folder slower to open).

A copy of the mail you send can go to an IMAP account's Sent folder:
Config → Identities → *Save sent mail to* (off by default, as Gmail and
some other providers keep sent mail themselves). The copy keeps Bcc as a
record of who got the message, and is stored at that mailbox's next
check (which sending starts); if the server cannot be reached, it waits
in the spool.

An IMAP4 mailbox from PostOffice 0.7, which has no encryption setting,
uses STARTTLS on its old port rather than sending the password in the
clear.

mbsync (isync) or OfflineIMAP can also keep a local Maildir in step
with an IMAP server in both directions (for working offline, say): folders, read
state, flags, deletions and moves. Set up a *Maildir* mailbox on that
directory with `mbsync -a` (or `offlineimap -o -u quiet`) as its *Fetch
command*: every check then brings new mail in and sends your changes
back.

## Replying and forwarding

- **Reply** (Alt+R) answers the sender: the Reply-To address if the
  message has one, otherwise From.
- **Reply All** (toolbar, Message menu, the message's right-click menu,
  Alt+Shift+R) puts the sender in To and everyone else the message went
  to (its To and CC) in CC.
- Your own addresses (those of all your identities) are left out, and
  each address appears only once. Replying to a message you sent goes to
  its recipients instead of to yourself.
- The identity is chosen from the address the message was sent to: mail
  to one of your identities is answered from that identity; otherwise
  the default identity is used.
- **Forward** leaves To empty for you to fill in, and keeps the
  original's attachments.
- **Redirect** (Message menu, Redir button) sends the message on
  unchanged, as it was received, to the addresses you give: the
  recipients see the original sender, with Resent-From, Resent-To and
  Resent-Date lines naming you. It is sent from the identity the message
  was addressed to (you can pick another), and a copy goes to Sent. Some
  mail servers only send messages whose From line is your own address
  and refuse a redirect; the message then goes to OutBox → Drafts with
  an explanation, and Forward is the way to pass it on.
- Names and subjects written in other character sets (`=?UTF-8?B?...?=`
  in the raw message) are shown decoded in replies, forwards and the
  quoted header lines, and encoded again when sent.

## Line length and format=flowed

The composer wraps what you type at 72 characters, on the screen as well
as in the message sent (a wider window leaves space on the right). The
width can be changed in **Settings → Style → Composer → Wrap lines at**
(60 to 100); it applies to composers opened afterwards.

Messages are sent as `format=flowed` (RFC 3676): each line of a wrapped
paragraph ends with a space. Mail programs that understand it
(Thunderbird, Apple Mail, mutt, most phone apps) join the lines again and
fit the paragraph to their window; others show ordinary 72-character
lines. Line breaks you type yourself stay as they are, and lines starting
with a space or "From " are protected as the standard describes, so
indented text and ASCII art in the signature come through unchanged.

Replies quote the original re-wrapped at the same width with `> ` on
every line; a word longer than a line, such as a link, is kept whole on
a line of its own. **Edit Draft** joins a draft's paragraphs again so
they re-wrap as you edit.

## Searching

**File → New Query** or the **Search** button opens the search window:

- **Find**: the text to look for. Part of a word is enough, and capitals
  do not matter (also for accented, Greek and Cyrillic letters).
- **In**: From, To or CC, Subject, Message text, or Anywhere (the headers
  and the text).
- **Where**: the folder that was open, or all folders of its mailbox.

The messages found are shown in a **Search results** folder of that
mailbox, which opens by itself. They can be read, answered, forwarded,
moved and deleted there as in their own folders. A new search replaces
the results; right-click the folder → **Close search results** (or
Folder → Delete folder while it is shown) removes it. It exists only in
Hawthorn, not on the server or on disk, and is gone after a
restart.

IMAP folders are searched by the server (IMAP SEARCH), so nothing is
downloaded. Whether the server decodes subjects and names written in
other character sets (`=?UTF-8?...?=`) when it searches depends on the
server: Dovecot does, some others do not. Local mailboxes (POP3, Maildir,
MH, mbox) are searched here, including text encoded as base64 or
quoted-printable; searching does not mark messages as read.

## Address book

**Addr** on the toolbar (or in the Mail Menu window), **File → Address
Book** (Alt+B), or the book button beside To, CC or BCC in a message you
are writing opens the address book. Each entry has a **nickname**, a
**full name** and an **e-mail address**; addresses are put in messages
as `Full Name <address>` (or just the address when there is no name).

- To add an entry, fill in the fields and press **Add** (or Enter).
  The fields are then cleared for the next entry.
- To change an entry, click it in the list: the button becomes **Save**.
  Change the fields and press Save. **New** (or clicking the chosen
  entry again with Ctrl) clears the fields for a new entry instead.
- Without a nickname, the first word of the name (or the part of the
  address before the @) is used. Nicknames must be different.
- **Delete** removes the selected entries, after asking. Ctrl+click or
  Shift+click selects several.
- **To**, **CC** and **BCC** put the selected entries in that field of
  the message the address book was opened from, or of a new message
  when it was opened from the toolbar or the menu. A double-click puts
  one entry in the field whose book button opened the address book (To
  otherwise). The window can stay open while you write.

**Message → Add Sender to Address Book**, or right-click a message →
**Add sender to address book**, opens the address book with the sender
filled in as a new entry: check it and press Save. If the address is in
the address book already, its entry is shown instead.

While you type in To, CC or BCC, entries whose nickname, a word of the
name or the address start with what you typed (two letters or more)
are listed under the field. Up and Down choose, Enter or Tab (or a
click) puts the entry in, and Escape closes the list.

The address book is kept with the settings (`postoffice/contacts` in
`~/.hawthorn/resource.rc`). The address book of PostOffice 0.7.3
(nickname and address only) is moved there when it is first opened.

## Printing

**File → Print Message** (Ctrl+P) or the **Print** button prints the
shown message: its From, To, Cc, Date and Subject, a list of its
attachments by name, and its text, as plain UTF-8 text with lines wrapped
at 80 characters. The text goes to the print command set in **Config →
Network → Print command**, `lpr $` by default, where `$` stands for the
file (without `$` the text is given on standard input). `lpr` is there
with CUPS and with the BSD print spooler (lpd); use `lpr -P name $` for
another printer than the default. If the command fails, what it said is
shown.

## Window layout

The striped handle at the left of the toolbar, and the one at the left of
the Mailboxes bar, move the toolbar or the folder list into a window of
its own. Close that window to put it back, or use **View → Toolbar in
Own Window** and **View → Folder List in Own Window**, which are ticked
while they are separate.

## Filters and Refilter

A local mailbox's folders are filters (Config → Mailfolders): each
incoming message goes to the first folder whose rules accept it, else to
the mailbox's default folder. Saving filter changes in Config sorts all
of the mailbox's messages again. **Message → Refilter** does the same for
the shown mailbox without changing anything in Config.

## Cut, Copy and Paste

- **Copy** and **Cut** put text on the clipboard, so **Paste** (or
  Ctrl+V) in another program pastes it; **Paste** takes the clipboard.
  Selecting text with the mouse still sets the X selection, which the
  middle mouse button pastes, as in other X programs.
- Shortcuts are Ctrl+X, Ctrl+C, Ctrl+V and Ctrl+A (Select All). The
  original Alt+X, Alt+C, Alt+V and Alt+A also work.
- **Main window, Edit menu:** Copy copies the text you selected in the
  message view (or in a text field); it is greyed out when nothing is
  selected. The message's right-click menu has Copy too. Cut and Paste
  work in a text field you are typing in. Select All selects all
  messages in the list.
- **Composer:** the Edit menu and the Cut, Copy and Paste buttons work on
  the header field you are typing in (To, CC, BCC, Subject), otherwise
  on the message text. Select All selects the whole message text.

## Sending mail

Sent messages wait in the outbox, which is emptied every 15 seconds.
Config → Network → *Send mail with* chooses how they are delivered:

- **System MTA (sendmail)**, the default for new setups: the message is
  given to `/usr/sbin/sendmail`, which Postfix, Exim, OpenSMTPD and
  msmtp-mta all provide. The MTA does the rest (TLS, login, retries).
- **msmtp**: the message is given to `msmtp`, configured in
  `~/.msmtprc`. msmtp uses the account whose `from` is the message's
  sender, or its default account, so one account per identity just
  works.
- **Built-in SMTP client (server per identity)**: Hawthorn sends
  the message itself to the mail server of the identity whose *Email
  From* address is the sender (Config → Identities → *Outgoing mail
  server*). See below.

For the first two, *Program* is the program to run (another path, or
`~/bin/...`, can be given). It is run as
`PROGRAM -i -f SENDER -- RECIPIENT...` with the message on standard
input; Bcc recipients are passed as arguments and the Bcc header is
removed. If the program fails, the message stays in the outbox, its
error (for example msmtp's) is shown once, and it is tried again at the
next round. Settings made before this option existed keep using the
built-in client until changed.

### The built-in SMTP client

Each identity has its own server: *Server*, *Port* (empty: 465 for TLS,
587 for STARTTLS, 25 without encryption) and *Encryption*:

- **TLS (port 465)**, the default: encrypted from the first byte
  (RFC 8314).
- **STARTTLS (port 587)**: the connection is upgraded before anything
  else is sent; a server that does not offer STARTTLS is refused, and so
  is one that sends data along with its STARTTLS answer.
- **None (port 25)**: only for a server on your own network, and never
  with a login.

*Username* and *Password* (or *Password cmd*, a command whose first line
of output is the password, such as `pass show mail/smtp`) log in to the
server; leave the user name empty for a server that takes your mail
without a login. The client uses the best method the server offers:
**SCRAM-SHA-256** (or SCRAM-SHA-1), where the password itself is never
sent and the server must prove that it knows it too, otherwise
**PLAIN** or **LOGIN** inside the encrypted connection. A SCRAM server
that asks for fewer than 4096 rounds or cannot prove itself is refused.
OAuth2 (needed by Microsoft 365, and by Gmail without an app password)
is not supported.

Certificates are checked as for POP3 and IMAP: the system's CAs, the
certificate store (Config → Certificates) and the host name, with no way
to skip the check. The client uses `EHLO` with this machine's full
domain name (or its address), honours the server's `SIZE` limit, sends
8-bit messages with `BODY=8BITMIME` and non-ASCII addresses with
`SMTPUTF8` (and refuses to send them to a server without those), and
escapes lines starting with a dot. The message is sent only if the
server accepts every recipient; otherwise nothing is sent and the
refused addresses are listed with the server's answer.

How the client was tested (a scripted server and a real Postfix with
Cyrus SASL), notes for common providers and a list of error messages
with what to do about them are in [docs/smtp.md](docs/smtp.md).

### When a message cannot be sent

A message is sent as soon as you press Send, and the OutBox (folders
*Queue*, *Sent* and *Drafts*) is also emptied every 15 seconds and at
**File → Check Mail**, which always tries every queued message at once.
What happens when sending fails depends on why:

| Why | What happens |
|---|---|
| Passing: the server cannot be reached, or answers "try later" (4xx) | Stays in Queue; tried again after 1, 5, 15 and 30 minutes, then every hour. After three days it moves to Drafts |
| The message: a refused recipient or sender, too large, 8-bit text or non-ASCII addresses the server does not take | Moves to OutBox → Drafts |
| The settings or server: login refused, certificate, no encryption offered, no server or identity set, the password command failed, or the server refuses for policy (5.7.x: relaying denied, a login needed, a sender the login may not use) | Stays in Queue, held until you fix it and use Check Mail |
| You pressed **Stop** | The connection is cut at once; the message stays in Queue, held until Check Mail |

Each reason is shown once per message. **Message → Edit Draft** opens a
message from Drafts in the composer, with its recipients, subject,
identity and text (the signature is added again when sent); sending it
queues the corrected message and removes the draft. Retry times are
kept in `~/.hawthorn/OutBox.box/retry.dat`, so they survive a restart.

Clicking a link runs the command in the preference
`postoffice/gui/action/http`, with `$` replaced by the URL. The default
is `xdg-open $`. The URL is passed to the shell as a separate argument,
so links in messages cannot inject commands.

## HTML messages

A message that has only an HTML version is shown as plain text made
from the HTML: paragraphs, headings (the first two underlined), lists,
quotes as `> ` lines, tables as rows of cells, preformatted text, and
the alt text of pictures as `[alt]`. Links are numbered `[1]`, `[2]`
in the text and listed at the end, where they can be clicked. Scripts,
styles and hidden text are left out, and nothing is loaded from the
network, so remote pictures and trackers are never fetched. The HTML
itself keeps an *Attachment* line, to save it or open it in a browser.

A message with both a text and an HTML version shows the text version.
Replies, Print and Search use the same text.

## Attachments

Each attachment of the message shown has an *Attachment* line (in the
link colour) with its number, name, type and size. Pictures (JPEG) and
named text files are shown in the message, and get a line after it.
Clicking a line offers:

- **Save as...**: the file requester, starting in the folder you saved
  to last (the first time `~/Downloads`, or your home folder), with the
  attachment's name filled in. The name is made safe: folder parts
  (`../`), leading dots and control characters are removed, so a file
  can only go where you choose. An existing file is replaced only after
  you confirm.
- **Open...**: always asks first, with a warning that attachments can be
  harmful. Programs, scripts, `.desktop` files, macro documents and
  similar files get a stronger warning. *Cancel* is the default (Return
  and Escape cancel); opening must be clicked. The file is written to a
  private folder, `~/.hawthorn/tmp` (readable only by you, never
  executable), and opened with the command in the preference
  `postoffice/gui/action/attachment` (`$` stands for the file; the
  default is `xdg-open $`), with the file passed as a separate argument
  as for links. The folder is emptied when Hawthorn starts and
  quits.

**Message → Save all attachments...** saves every attachment of the
message into a folder you choose; an existing file is kept and the new
one is saved as `name (2).ext`.

### Sending attachments

In the composer, **Attach** (also the small paperclip button) picks a
file with the file requester, starting in the folder you attached from
last. Files can also be dragged from a file manager onto the message
text. Attached files are listed under the headers with their size and
type; select one and press **Remove** to take it off. When the
attachments together pass 10 MB you are asked first, since many mail
servers refuse large messages and attachments grow by about a third
when sent.

A message with attachments is sent as `multipart/mixed`: the text
first, then each file in base64 with its name (non-ASCII names are
encoded as in RFC 2231). The copy kept in Sent has the attachments too.
**Forward** keeps the original's attachments (remove any you do not
want), and **Message → Edit Draft** brings back a draft's attachments.

## Storing mail in PostgreSQL

Each mailbox can keep its downloaded messages in PostgreSQL instead of
GDBM files. In Config → Mailboxes, set *Store mail in* to PostgreSQL and
enter a libpq connection string, for example
`host=localhost dbname=hawthorn user=me`. Leave the password out and
put it in `~/.pgpass`. The tables (`po_messages`, `po_parts`) are created
on first use; `docs/postgresql-storage.sql` shows them. Messages from
several mailboxes and users can share one database.

## Fetching mail with getmail or fetchmail

Maildir, MH and mbox mailboxes can have a *Fetch command* (Config →
Mailboxes, in place of the collection method). It is run with
`/bin/sh -c` before every check of that mailbox: at startup, on *Check
Mail* (Alt+L) and at the mailbox's interval, and then the mailbox is
read. For example:

    getmail --rcfile work.rc
    fetchmail -s
    getmail --rcfile personal.rc && getmail --rcfile lists.rc

The command should deliver into this mailbox (getmail's destination,
fetchmail through procmail and so on). While it runs, the status bar
says so; it is stopped after five minutes. If it fails, its last lines
of output are shown, once until the error changes or a run succeeds,
and the mailbox is read anyway. Moving or copying messages into the
mailbox does not run it. Leave the field empty if mail is fetched some
other way (cron, a fetchmail daemon).

## Maildir mailboxes

The *Maildir* protocol reads a Maildir on this computer, such as
`~/Maildir` filled by getmail. Maildir++ subfolders (`.Work`,
`.Lists.2025`) appear as folders by themselves. Opening a message sets
its seen flag in the Maildir, deleting it deletes the file, and changes
made by other programs show up on the next check. Messages can be
dragged onto another folder (Ctrl+drag copies) or moved or copied with
the *Message* menu or a right-click, also from other mailboxes into a
Maildir; they can be flagged with *Mark* and marked unread, and replies
and forwards set the replied/passed flags. Folders can be created,
renamed and deleted with a right-click in the folder tree or the
*Folder* menu. See [docs/maildir.md](docs/maildir.md).

## MH mailboxes (nmh)

The *MH (nmh)* protocol reads the mail folders of nmh, from the `Path:`
in `~/.mh_profile` (or a directory given in the settings). Every folder,
nested ones too, appears by itself, and nmh can be used on the same
folders at the same time. Read state is the profile's Unseen-Sequence;
flagged, replied and forwarded are the sequences `flagged`, `replied` and
`forwarded`, changed under nmh's lock without touching other sequences.
Deleting works like `rmm` (the profile's `rmmproc`, or a rename to
`,NUMBER`), messages can be moved and copied in and out like with
Maildir, and folders can be managed the same way. See
[docs/mh.md](docs/mh.md).

## Source layout

| Path | Contents |
|---|---|
| `src/postoffice/` | The application |
| `src/postoffice/helpdesk.fld`, `filereq.fld` | User interface, edited with FLUID |
| `src/postoffice/icons/` | XPM icons and banner artwork |
| `docs/` | IMAP, Maildir, MH and SMTP guides, the PostgreSQL storage schema |
| `data/` | Icon (SVG and PNGs), desktop entry, manual page |
| `.github/workflows/` | GitHub Actions: builds on every push, release tarballs from tags |
| `include/` | Application headers |
| `src/toggletree/` | Fl_Toggle_Tree widget (Maarten de Boer, James Dean Palmer), patched |
| `src/fl_editor/` | Fl_Editor text editor widget and librcl (Robert Kesterson) |

## Editing the user interface

`helpdesk.cpp/.h` and `filereq.cpp/.h` are generated by FLUID from the
`.fld` files and are committed so that building does not require FLUID.
After changing the interface, regenerate them from `src/postoffice`
(FLUID is in the Debian package `fluid`):

    cd src/postoffice
    fluid -c -o helpdesk.cpp -h helpdesk.h helpdesk.fld
    fluid -c -o filereq.cpp -h filereq.h filereq.fld

Run FLUID from that directory so it finds the images under `icons/`.

Two conventions in the `.fld` files:

- Windows are `type Single` (unbuffered), as in the original. FLUID 1.4
  treats windows without a type as double-buffered.
- The localization macro takes the widget explicitly: `xloc(o, "name")`.

## Changes from PostOffice 0.7.3

See the git history for details. In summary:

- Ported from the bundled FLTK 1.0.4 to the system FLTK 1.4; UI code
  regenerated with FLUID 1.4.
- CMake build replaces the Perl configure script and per-host
  Makefiles. The bundled GNU DBM 1.8.0 was replaced by the system
  library.
- 64-bit fixes (pointers stored in `int`), C++17 fixes.
- Security: links in messages could run shell commands when clicked.
- The builder's user and host name are no longer recorded in the build
  and sent in the `X-Mailer` header of every message.
- Memory and logic bugs found by compiler warnings and by
  AddressSanitizer/UBSan, among them a use-after-free when a send failed,
  reading before buffers, non-virtual destructors on polymorphic trees,
  `new[]`/`delete` mismatches, missing return values, and
  File → Configure doing nothing.
- JPEG attachments are decoded with FLTK's image support instead of
  libjpeg through a temporary file.
- PostgreSQL mail storage. The SQL (MySQL) mailbox of 0.7.3 was rebuilt
  for PostgreSQL during the beta and then removed in 0.9.4 (too much
  work for too little use); mailboxes of that kind are removed from the
  settings, with a notice, when 0.9.4 starts. MySQL support was removed.
- Maildir mailboxes with Maildir++ folders and two-way flag sync;
  moving messages by drag and drop or the Message menu; flagged,
  replied and passed flags; folders deleted on disk leave the list.
- Moving and copying messages between mailboxes into Maildir (exact
  copies, fetched again from the source; rebuilt from the local copy
  only if the source no longer has it); folder management for Maildir;
  Mark as unread; right-click menus on messages and folders. Selecting
  a mailbox itself makes it the current mailbox for Check.
- Replies use the original's Message-ID header for In-Reply-To and
  References (they used the internal id, which is not a Message-ID for
  Maildir messages).
- Edit → Select All (Alt+A, or Ctrl+A in the main window when no text
  field has the focus) selects every message in the list, also those in
  closed threads, for Move, Copy, Delete or Mark. It was an empty stub.
- Ctrl-click in the message list adds to the selection (it cleared it:
  the Ctrl bit was passed where 1 was expected). Clearing an empty list
  no longer crashes.
- Encoded words in headers (`=?UTF-8?B?...?=`) are decoded in the
  message list, the message view and the window tabs; 8-bit headers
  without a character set are read as ISO-8859-1.
- Security review (Stage 1): no unencrypted POP3/IMAP login (the *None*
  choice is gone; old settings use STARTTLS, which fails safely if the
  server cannot); header values sent can no longer carry a line break
  that starts another header (an encoded CR LF in a subject, or a pasted
  one); a lone CR in the text is a line end also for sendmail and msmtp;
  mailbox index and mbox state files are created readable by you only
  (0600). The IMAP *LOGINDISABLED* message says that password logins
  are off on the server instead of asking for TLS.
- Sent mail says it is UTF-8 (`MIME-Version`, `Content-Type: text/plain;
  charset=UTF-8`, `7bit`/`8bit`), and a subject, organization or display
  name with non-ASCII text is sent as encoded words. Before, other mail
  programs had to guess the character set of text such as an ASCII-art
  signature with box-drawing characters.
- The text editor (message composer and signature) works on whole UTF-8
  characters: the cursor, Delete, Backspace and line wrapping split
  them before, which could leave broken bytes in the text.
- Config → Identities: the signature editor is taller (about six lines),
  is greyed out with the other fields until an identity is chosen, and
  keeps a change to the signature alone (it was saved only when another
  field changed). The unfinished *Primary Box* and *Message Header*
  controls from 0.7.3 were removed. Deleting the selected identity no
  longer leaves its fields editable (they wrote into the deleted
  entry). The Config window is a little taller so the outgoing server's
  notes fit with larger fonts.
- The window handles up to 500 waiting notices per pass instead of one,
  so thousands of new messages arrive in seconds instead of minutes.
- The shared string table of message envelopes counted references from
  0, so freeing two messages with an identical sender, subject or date
  freed the text while one still used it; it also had no lock although
  every mailbox thread uses it.
- The settings file accepts names with spaces (folders from the
  database). Two fields on the unfinished Language tab no longer
  overwrite the selected mailbox's settings when typed in.
- Deleting a message no longer hangs the program; the message list keeps
  its scroll position.
- Deleting (or moving out) a message in an mbox mailbox removes it from
  the mbox file (0.7.3 only hid it). The file is locked with fcntl and a
  `.lock` file, the rest of the file is kept in a safety copy in
  `~/.hawthorn` while it is rewritten, and changes made to the file by
  other programs are detected by Message-ID. If the file is locked by
  another program the message is hidden and deleted at a later check;
  a read-only mbox can be read, and deleting there only hides.
- MH folders (nmh) as mailboxes, sharing their code with Maildir in a
  common base for mailboxes kept in local files. Folder name rules and
  the fixed inbox come from the mailbox type. Folders whose settings were
  not saved (after a crash) are made again from the message index
  instead of their messages being lost from view.
- Outgoing mail can be delivered by the system MTA (`/usr/sbin/sendmail`,
  the default for new setups) or msmtp instead of the built-in SMTP
  client, and their errors are shown (the built-in client ignores its own). The outbox
  is saved as soon as messages are sent, so a crash right after sending
  no longer sends them again.
- Only Linux and the BSDs are supported: the IRIX, Solaris/SunOS,
  old-FreeBSD and Windows code was removed, along with the `LINUX`
  build define. Connection addresses are formatted with `inet_ntop`
  instead of a byte-order guess that printed some of them backwards.
- POP3 rewritten on a new network layer (`netstream.cpp`): TLS (995) and
  STARTTLS with certificate and host name checks and an optional own CA,
  a password command, one session per operation, lines of any length,
  dot-unstuffing, stable IDs for messages without a Message-ID, and
  deletion only after messages are saved. Deletions are sent in one
  session, and messages expired as headers leave the list.
- The old IMAP4 client was removed (it could not work); a new one is
  being built on libetpan (step 1: connecting, logging in and folders;
  step 2: reading mail; step 3: read state and flags both ways; step 4:
  delete to the Trash, moves and copies, sent mail to the Sent folder;
  step 5: push with IDLE, quiet reconnecting, QRESYNC), and IMAP4
  mailboxes keep their settings.
- Move to folder, Copy to folder and dragging messages work for IMAP
  folders too (they were for Maildir and MH).
- The flagged, replied and forwarded flags of messages are kept in the
  mailbox index, so they survive a restart for every mailbox type.
- How many messages of a folder the list shows (1024 in PostOffice 0.7)
  is a setting: Config → Style → *Message list*, 0 for all.
- Folder filters made for a mailbox's folders now escape `*` and `?` in
  the folder name, so a folder called `Lists*` no longer takes the
  messages of `Lists2`.
- The settings file and `uidl.dat` are private (mode 600). Long error
  messages are wrapped. Changing mailbox settings no longer leaves the
  window pointing at a deleted mailbox (a crash when its next message
  arrived).
- Maildir, MH and mbox mailboxes can run a fetch command such as getmail
  or fetchmail before every check, with its errors shown.
- MIME: nested multiparts, parts without headers, boundaries of any
  length, RFC 2231 file names, and base64 or quoted-printable text in any
  character set are shown correctly (8-bit text without a character set
  is read as ISO-8859-1). `https://` and `ftp://` links are recognized.
- Copies of POP3 messages are fetched again from the server when it
  still has them; rebuilt copies keep each part's transfer encoding.
- Message texts are synced to disk with the mailbox index, and a GDBM
  store whose index lost messages in a crash repairs it on reading
  (such messages showed up empty).
- The settings store (`Var`) deleted and renamed the wrong entries and
  miscounted them; escaped separators in settings now work. Deleting a
  message updates the count beside the mailbox, and rebuilding the
  mailbox list keeps the selection and scroll position.
- The composer's Message → Send and Discard menu items work. Recipient
  lists with quoted names, comments and groups are split correctly.
  Deeply quoted replies no longer overflow a buffer.
- Settings that do not apply to a mailbox type (collection method,
  expiry on the server) are greyed out. Fixed-size `sprintf` calls were
  replaced by `snprintf`.
- A new built-in SMTP client (TLS, STARTTLS, login with SCRAM-SHA-256,
  PLAIN or LOGIN, SIZE, 8BITMIME, SMTPUTF8,
  dot-escaping, every recipient checked) with a server per identity; the
  old one could cut a message short at a line holding a single dot and
  spoke only plain SMTP on port 25. Sending a message with an empty body
  no longer reads past the end of a buffer. Tested against Postfix 3.11
  with Cyrus SASL (every login method, TLS and STARTTLS, refusals).
- Sending: temporary failures are retried at growing intervals for three
  days, refused messages go to OutBox → Drafts (Message → Edit Draft),
  Stop cuts a send off, and Check Mail also sends the queue. A message
  queued less than two minutes before a crash is no longer lost. Error
  dialogs show e-mail addresses whole (FLTK read the "@" as a symbol).
- A certificate store for local CAs (Config → Certificates), trusted by
  every TLS connection on top of the system's CAs. The file requester
  takes a full path typed as the file name.
- Keyboard navigation in the message list (after clicking it): Up/Down,
  Page Up/Down and Home/End move the selection and keep it in view; Right
  opens a thread and Left closes it (on a reply, Left goes to the message
  it answers). The message is shown once the keys pause. The mailbox
  list keeps its selection when it is rebuilt more than once.

## Versions

- **0.8.x** (as Neo-PostOffice): one release per finished stage of work, each tagged in git
  (`v0.8.1`, `v0.8.2`, ...).
  - 0.8.1: security fixes (no unencrypted POP3/IMAP login, no header
    injection, private mailbox files).
  - 0.8.2: saving and opening received attachments.
  - 0.8.3: sending attachments.
  - 0.8.4: Reply All; replies and forwards show decoded names and
    subjects; Forward leaves To empty.
  - 0.8.5: Cut, Copy and Paste with the clipboard; accented letters at
    the end of words in headers fixed.
  - 0.8.6: the composer wraps lines at 72 characters (adjustable) and
    sends format=flowed; the unused Template menu is removed.
- **0.9.x**: the beta. 0.9.0 has all the features planned for 0.8.x
  (attachments, Reply All, clipboard, line wrapping). The 0.9.x releases
  finish or remove the controls the original author left without code
  (Redirect, Refilter, Print, Search, the address book), fix the known
  issues below and add packaging.
  - 0.9.0: feature-complete beta.
  - 0.9.1: Redirect, printing, Refilter; the separate toolbar window
    works and View menu items put separated windows back; the unused
    MySQL directory setting is removed.
  - 0.9.2: Search.
  - 0.9.3: the address book: full names, editing, Add Sender, and
    addresses completed while typing in To, CC and BCC; the Search
    results folder is no longer saved with the settings, and From, To
    and Subject searches in POP3 mailboxes find messages not yet opened.
  - 0.9.4: settings saved whenever they change (safely); HTML-only
    messages shown as readable text; copies rebuilt from the local copy
    keep nested multiparts; the SQL mailbox is removed.
  - 0.9.5: packaging: `make install` puts in a man page, a desktop menu
    entry and an icon (also the window icon); `--help` and `--version`;
    GitHub Actions builds on Debian, FreeBSD and NetBSD, and release
    tarballs made automatically from version tags.
- **1.0.0**: the first release named Hawthorn (up to 0.9.5 the releases
  are Neo-PostOffice), after the release candidates have been in daily
  use for a while without serious bugs. From then on, 1.0.1 and so on
  for fixes, 1.1.0 for new features. Planned for 1.1: PGP signing and
  encryption, more printing options, translations and OAuth2 logins
  (for Gmail and Outlook); there are no new features before 1.0.
  - 1.0.0-rc1: renamed Hawthorn (program `hawthorn`, settings moved from
    `~/.postoffice` to `~/.hawthorn` on first start, `postoffice` kept
    as a link) with a new icon; the message list keeps its place after
    Delete, Flag and Mark and shows the next message after a delete; IMAP
    asks the server before reporting a message as gone; the licence is
    now the GNU GPL, version 3 or later (was LGPL 2.1). Feature freeze:
    only bug fixes until 1.0.0.
  - 1.0.0-rc2: fixes found by building on every supported system: a
    debug or error message could overrun its 1 KB buffer; a time was
    printed with the wrong format where `time_t` is a `long long`
    (OpenBSD); the file requester could cut off long paths; plus fixes
    for compiler warnings. Ubuntu 26.04 LTS and OpenBSD 8.0 are
    now built by CI, and the README has build and install instructions
    for each supported system and a guide for other Linux distributions.
  - 1.0.0-rc3: with all headers shown, long header names (such as
    `X-Spam-Checker-Version` or `ARC-Message-Signature`) no longer run
    into the values: the name column is as wide as the longest name of
    the message, up to a third of the window, and a name longer than that
    is cut off with "…".
  - 1.0.0-rc4: fixes from a check for buffer overruns and thread races
    (with AddressSanitizer and ThreadSanitizer). Forwarding a message
    with a line over 4 KB overflowed a buffer; the status line could
    overflow with several mailboxes checking at once; long IMAP folder
    names were cut short, so folder commands could act on another
    folder. The window no longer freezes more and more during a long
    session (the mailbox lock's waits grew without limit; it is now the
    system's reader/writer lock). Deleting a message while its text was
    downloading, or while it was being sent from the outbox, could crash;
    new mail is now filed under the mailbox lock, and only the window
    drops other messages' text from memory. Settings and job status are
    safe to read while they change, and quitting or starting can no
    longer wait for ever for a thread that has already finished.
  - 1.0.0-rc5: pressing Delete while a picture in a message was being
    shown, or while a long folder list was being filled, could free what
    was being drawn; clicks now wait until the drawing is done. A message
    is shown under its mailbox's lock, so new mail arriving cannot change
    it while it is drawn. A setting name or value longer than the
    settings loader's buffers (256 and 768 bytes) overran them when the
    settings were read; lines are now read whole. Setting names are no
    longer cut off at 127 characters, so IMAP folders with long names no
    longer share settings. An empty folder tree no longer crashes when
    moving back through it.
  - 1.0.0-rc6: the last fixes from the audit. A setting ending in a
    backslash was read one byte past its end. The mbox index, the
    mailbox index and the file requester's parent folder used 256-byte
    paths, which a long home directory or mailbox name overran; the mbox
    index also split Message-IDs longer than 511 characters. Marking
    messages read, unread or flagged could lose a change made at the same
    moment by a mail check; flags are now changed under the mailbox lock.
    Unused network code left over from PostOffice 0.7.3 was removed.
  - 1.0.0-rc7: the composer's Crypt button, which did nothing, is
    removed until encryption comes in 1.1. If FLTK 1.3 is installed
    alongside FLTK 1.4, the build now uses FLTK 1.4's headers, and stops
    with a clear message if it can only find older ones.
  - 1.0.0-rc8: settings values with a `"`, a backslash or a line break
    (a name like `Lee "Dee" Curtis`, a password with a quote) are saved
    escaped and read back whole; they were cut off at the quote. The
    Language tab, which was not connected to anything, is hidden until
    translations come in 1.1. Two Config → Mailfolders buttons that did
    nothing are removed (folders are renamed as you type), and the grips
    and the Mailboxes headers no longer press in like buttons. Renaming
    a subfolder with a long name renamed the wrong entry.
  - 1.0.0-rc9: setup wizard: it asks for the server type (POP3 or IMAP4)
    as well as its address; the "autoconfig URL" page, which nothing
    used, is gone; the licence line no longer runs past the panel; spelling
    fixes. The About box text fits its frame. With wider fonts (such as
    DejaVu Sans, which many Linux systems use for Helvetica) the toolbar's
    Reply All label no longer runs into its icon, and the Certificates
    tab's text, the Mailboxes tab's expiry note and the Style tab's labels
    fit.
  - 1.0.0-rc10: the setup wizard now covers everything needed to send
    and receive mail: a signature on the identity page (name and email
    address are required), TLS or STARTTLS for the incoming server, a
    new page for outgoing mail (Hawthorn's SMTP client with server,
    encryption and login, filled in from the incoming login, or this
    computer's mail program), and a page to add a private CA's
    certificate. Closing the wizard window no longer leaves Hawthorn
    waiting. Pressing Return in the file requester's folder field could
    crash it.
  - Since rc10: the wizard's last page greys out what does not apply
    (the folder options for IMAP4, everything when no incoming mailbox
    was set up) and says why. Its mailing-list and bounce folders work
    with today's mail: lists are recognised by their List-Id header and
    bounces by a From of MAILER-DAEMON or postmaster (0.7.3 looked for
    old Majordomo and lowercase mailer-daemon Sender headers). A folder
    filter on the message's first header never matched.

## Reporting bugs

Info → Build Configuration → **Bug Report** opens a new issue on
[GitHub](https://github.com/dleecurt/Hawthorn/issues) in your web
browser, with the version details filled in (it uses the browser command
set for links; a GitHub account is needed to send it). The old address,
bugs@tarball.net, no longer exists.

## Usenet (NNTP) removed

Reading and posting Usenet news is gone: the NNTP mailbox type, its Config
page, the wizard's news server page, the composer's Newsgroups field and
the group list window. A news mailbox in settings from PostOffice 0.7 is
removed at the next start, with a note saying where its saved articles
remain (they are not deleted). A message in the outbox with no mail
recipient goes to OutBox → Drafts with a note, and the composer no longer
sends a message without To, CC or BCC. A *Newsgroups* header on received
mail is still shown, and filters can still match it.

## The name

Before 1.0 this project was **Neo-PostOffice**, the program was
`postoffice` and its settings were in `~/.postoffice`. It is now
**Hawthorn**, after the hedgerow tree, following the Unix mail clients
Elm and Pine.

Upgrading needs nothing from you:

- The first time `hawthorn` starts, `~/.postoffice` is renamed to
  `~/.hawthorn` (same files, same layout), the folder paths in the
  settings are updated, and `~/.postoffice` is left as a link to
  `~/.hawthorn` so anything that still uses the old path keeps working.
  A message says so once. If the folder cannot be renamed,
  `~/.hawthorn` is made a link to `~/.postoffice` instead.
- `postoffice` is installed as a link to `hawthorn` (and `man
  postoffice` shows this manual page) for now.
- The GitHub repository moved from `dleecurt/Neo-Postoffice` to
  `dleecurt/Hawthorn`; GitHub forwards the old address.

## Credits

Hawthorn is based on PostOffice by **Pim van Riezen** (main development),
with **Vadim Kogan** (special ops and architecture) and **Eric the
Pezking** (IMAP4 and more), Mad Science Labs, Rotterdam, 1999–2000. The
About box keeps their names. The text editor widget (Fl_Editor) is by
**Robert Kesterson**, and the folder tree (Fl_Toggle_Tree) by **Maarten de Boer** and **James Dean
Palmer** (the Flek development team).

## Known issues and ideas

Found while modernizing and left for later:

- The built-in SMTP client and IMAP do not support OAuth2 logins.
- Copies rebuilt from the local copy (when the source no longer has the
  original) keep the nesting of multiparts only for messages downloaded
  by 0.9.4 or later; older ones are rebuilt as one `multipart/mixed`.

## License

From 1.0 Hawthorn is licensed under the **GNU General Public License,
version 3 or (at your option) any later version** (see `LICENSE`). Up to
0.9.5 (as Neo-PostOffice) it was under the GNU Lesser General Public
License 2.1, like PostOffice; section 3 of that licence allows a copy to be
put under the GPL instead, which is what 1.0 does. The notices in the
source files say so; their author and copyright lines are unchanged.

The bundled components keep their own licences, which allow them to be
part of a GPL program:

- **Fl_Toggle_Tree**: GNU Library General Public License (see
  `src/toggletree/README`).
- **Fl_Editor / librcl**: the same licence as FLTK, the GNU Library
  General Public License (see `src/fl_editor/README.TXT`).

Hawthorn links against the system FLTK (LGPL with exceptions), GDBM (GPL
3 or later), OpenSSL (Apache 2.0, from OpenSSL 3), and optionally
libetpan (BSD) and libpq (PostgreSQL licence), all of which can be
combined with a GPL 3 program.

Copyright (C) 1999–2000 Pim van Riezen / Mad Science Labs. Original
copyright notices are kept in all source files.
