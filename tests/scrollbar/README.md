# GTK2 scrollbar / system-zlib regression (Linux)

This test adds no changes to the application or its build settings.
It tests both editor builds: the GTK2 scrollbar is shared by GtkTextView and
GtkSourceView. Build the desired variant before running the test.

## Requirements

A C++ compiler, pkg-config, binutils (`nm`, `readelf`), GTK2 development files,
zlib development files and an X display. The PNG loader and the pixbuf theme
engine must be installed to test a PNG-based theme such as flat-grey-rounded3.
Xvfb is optional for headless use.

## Run

From the repository root:

```sh
make -j2 GTKSOURCEVIEW=0
sh tests/scrollbar/run.sh
```

For GtkSourceView, use `make clean` followed by `make -j2 GTKSOURCEVIEW=1`,
then run the same test. This requires gtksourceview-2.0 development files.

Select EasyOS's theme explicitly when testing in another desktop environment:

```sh
GTK2_RC_FILES=/usr/share/themes/flat-grey-rounded3/gtk-2.0/gtkrc \
  sh tests/scrollbar/run.sh
```

For a headless system:

```sh
GTK2_RC_FILES=/path/to/flat-grey-rounded3/gtk-2.0/gtkrc \
  xvfb-run -a sh tests/scrollbar/run.sh
```

You may pass the installed program as the first argument:
`sh tests/scrollbar/run.sh /usr/bin/notecase`.
An optional `NC_SCROLLBAR_SCREENSHOT=/tmp/notecase-scrollbar.png` saves the
GTK2 test window; it is not a screenshot of the complete NoteCase application.

## Checks

- The actual NoteCase executable exports no bundled zlib functions and has
  a direct dependency on the system libz.so. An old executable fails here.
- System zlib compresses/decompresses a sample and GTK's PNG decoder works.
- A long GtkTextView has a vertical scrollbar with a nonzero thumb area.
- The selected theme draws a slider visually distinct from the trough.
- Simulated thumb dragging moves the adjustment; wheel scrolling works.
- Short text hides the scrollbar under the automatic policy.

The small GTK2 harness tests the shared scrollbar behavior, not every NoteCase
window or the editor's highlighting. For release validation, also open a long
node in the full application and drag the scrollbar with a mouse/touchpad.
No theme, note, installed program or repository source is changed by the test.
A nonzero exit status means a failed check or missing prerequisite, not a pass.
