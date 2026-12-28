NoteCase 2.0-easyos with GtkSourceView
======================================

GtkSourceView variant of NoteCase 2.0-easyos, kept in its own
repository (notecase-easyos-gtksourceview) so the tested
GtkTextView-only tree stays untouched. Based on the original
NoteCase 1.9.8 by Miroslav Rajcic (BSD-3-Clause) with Barry
Kauler's EasyOS/OpenEmbedded patches.

Quick install and compile guide: [install-compile-guide.txt](install-compile-guide.txt)

New features and fixed bugs compared with the original 1.9.8
(Markdown/OPML import+export, enchant spellcheck, Open in Geany,
background PDF export, word count crash fix, attachment fixes
and more) are listed in changelog.txt.

Build (devx side, where the headers are):
  make clean
  make GTKSOURCEVIEW=1 -j$(nproc)   # GtkSourceView editor
  cat bin/.editor-mode              # must say: gtksourceview
  ldd bin/notecase | grep gtksourceview

  make clean
  make GTKSOURCEVIEW=0 -j$(nproc)   # plain GtkTextView, light Bash/C
  cat bin/.editor-mode              # must say: gtktextview

Plain "make" auto-detects gtksourceview-2.0 via pkg-config.
Switching variant always needs "make clean" first: the objects do
not track the flag, and a mixed build would look current but not be.

Run on the main side from the build folder: ./bin/notecase
Close other NoteCase windows first so another binary is not the
one that opens.

Known limitation: the gtksourceview in the EasyOS devx is linked
against libxml2.so.16, while the main system only has
libxml2.so.2, so it does not link or run on the main side as-is.
Rebuild gtksourceview-2.10.5 from patched source against the
system libxml2 and install it first, then build NoteCase with
GTKSOURCEVIEW=1. GCC 14 needs
CFLAGS="-Wno-error=incompatible-pointer-types -Wno-error=implicit-function-declaration"
for gtksourceview itself. The GtkTextView variant needs no
gtksourceview at all.

Tested on EasyOS 26.12.2026, both variants: compiled and ran
stably, no grey window, no freeze. GtkSourceView: import works,
imported bash script highlighted immediately, 1800-line shellcms
imported and scrolled without problems, spellcheck Finnish and
English, word count does not crash, line numbers on/off persist
across restart, Markdown import fine, OPML URLs show in the right
pane, image node scales with the window, Open in Geany works,
attachment drag-and-drop No/Yes works, extensionless Pup-SysInfo
attachment opens in Geany, Save to file kept its exact size
(50 bytes), drive_all PDF export produced 13 pages.
GtkTextView variant: bash highlighting, PDF export and spellcheck
working.

The gtksourceview/ folder in this repository contains the
ready-patched gtksourceview-2.10.5 source
(gtksourceview-2.10.5-patched.tar.gz), the original tarball and
the two patches, with build instructions in
gtksourceview/README.txt. Build and install gtksourceview
first, then NoteCase with GTKSOURCEVIEW=1.

## GtkSourceView .pet package

A clean EasyOS 7.6 devx does not include gtksourceview. Download and install the ready-made package first, then build NoteCase:

- [gtk-sourceview-2.10.5.pet](https://github.com/pemasu/notecase-easyos-gtksourceview/raw/main/releases/gtk-sourceview-2.10.5.pet) — patched GtkSourceView 2.10.5 built against libxml2.so.2, with headers and pkg-config file. Release notes: https://github.com/pemasu/notecase-easyos-gtksourceview/releases/tag/gtksourceview-2.10.5-pet

After installing the .pet, run `ldconfig`, check `pkg-config --modversion gtksourceview-2.0` prints `2.10.5`, then `make clean && make GTKSOURCEVIEW=1 -j$(nproc)`.

## Ready-made .pet packages

Easiest way: install the NoteCase package:

- [notecase-2.0-easyos.pet](https://github.com/pemasu/notecase-easyos-gtksourceview/raw/main/releases/notecase-2.0-easyos.pet)

The NoteCase package contains the stripped GtkSourceView-enabled binary and replaces `/usr/bin/notecase`. It also installs `/usr/bin/notecase-html-to-pdf.sh` for PDF export. In many EasyOS installs that is all that is needed: the binary has been tested running without a separate gtksourceview installation.

If NoteCase does not start, run `notecase` in a terminal. If it reports `error while loading shared libraries: libgtksourceview-2.0.so.0: cannot open shared object file`, install the gtksourceview package as well and run `ldconfig`:

- [gtk-sourceview-2.10.5.pet](https://github.com/pemasu/notecase-easyos-gtksourceview/raw/main/releases/gtk-sourceview-2.10.5.pet)

## License

NoteCase is licensed under the BSD-3-Clause license, see the LICENSE
file in this repository (original copyright Miroslav Rajcic).

The bundled GtkSourceView 2.10.5 in the `gtksourceview/` folder is
licensed under the GNU Lesser General Public License (LGPL), see the
COPYING files in that folder.
