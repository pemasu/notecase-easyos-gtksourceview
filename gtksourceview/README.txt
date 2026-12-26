Building gtksourceview-2.10.5 for EasyOS
========================================

Why this is needed: the gtksourceview in the EasyOS devx is
linked against libxml2.so.16, while the main system only has
libxml2.so.2, so NoteCase built against the devx copy does not
link or run on the main side. Rebuilding gtksourceview against
the system libxml2 fixes that.

This folder contains:
  gtksourceview-2.10.5-patched.tar.gz   ready-patched source
  gtksourceview-2.10.5.tar.bz2          original source
  0001-test-widget.c-fix-non-literal-format-string-issues.patch
  suppress-string-format-literal-warning.patch

The patched tarball already has both patches applied (verified
against the original: only gtksourceview/gtksourceprintcompositor.c
and tests/test-widget.c differ). Build and install it first, on
the devx side:

  tar xzf gtksourceview-2.10.5-patched.tar.gz
  cd gtksourceview-2.10.5
  ./configure --prefix=/usr
  make CFLAGS="-Wno-error=incompatible-pointer-types -Wno-error=implicit-function-declaration" -j$(nproc)
  make install
  ldconfig
  pkg-config --modversion gtksourceview-2.0   # must print 2.10.5

The CFLAGS above are needed with GCC 14, which otherwise turns
old incompatible-pointer-type warnings in this 2012-era code
into errors.

Then build NoteCase itself (see ../README.md):
  make clean && make GTKSOURCEVIEW=1 -j$(nproc)

gtksourceview is LGPL-2.1-or-later; its licence texts are
inside the tarballs (COPYING, COPYING.lib). NoteCase itself is
BSD-3-Clause, see ../docs/license.txt.
