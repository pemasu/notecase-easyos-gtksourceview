#include <gtk/gtk.h>
#include <stdio.h>
#include <string.h>
#include <dlfcn.h>
#include <zlib.h>
#include <stdlib.h>

static const unsigned char png_data[] = {137,80,78,71,13,10,26,10,0,0,0,13,73,72,68,82,0,0,0,8,0,0,0,8,8,2,0,0,0,75,109,41,220,0,0,0,15,73,68,65,84,120,156,99,152,128,3,48,12,45,9,0,51,62,108,1,255,236,250,47,0,0,0,0,73,69,78,68,174,66,96,130};

static void flush_events() {
  for (int i = 0; i < 100 && gtk_events_pending(); ++i) gtk_main_iteration();
  gdk_display_sync(gdk_display_get_default());
}
static void check(bool condition, const char *message) {
  if (!condition) { fprintf(stderr, "FAIL: %s\n", message); exit(1); }
  printf("PASS: %s\n", message);
}
static void pointer_event(GtkWidget *bar, GdkEventType type, double x, double y) {
  GdkEvent *event = gdk_event_new(type);
  if (type == GDK_MOTION_NOTIFY) {
    event->motion.window = (GdkWindow *)g_object_ref(bar->window);
    event->motion.time = GDK_CURRENT_TIME;
    event->motion.x = x; event->motion.y = y;
    event->motion.state = GDK_BUTTON1_MASK;
  } else {
    event->button.window = (GdkWindow *)g_object_ref(bar->window);
    event->button.time = GDK_CURRENT_TIME;
    event->button.x = x; event->button.y = y;
    event->button.button = 1;
    event->button.state = type == GDK_BUTTON_RELEASE ? GDK_BUTTON1_MASK : 0;
  }
  gtk_widget_event(bar, event);
  gdk_event_free(event);
  flush_events();
}
int main(int argc, char **argv) {
  gtk_init(&argc, &argv);
  const char input[] = "NoteCase uses system zlib for document compression";
  unsigned char compressed[256], restored[256];
  uLongf compressed_size = sizeof(compressed), restored_size = sizeof(restored);
  check(compress(compressed, &compressed_size, (const Bytef *)input, sizeof(input)) == Z_OK, "system zlib compresses document data");
  check(uncompress(restored, &restored_size, compressed, compressed_size) == Z_OK && restored_size == sizeof(input) && memcmp(restored, input, sizeof(input)) == 0, "system zlib decompresses document data");
  GdkPixbufLoader *loader = gdk_pixbuf_loader_new_with_type("png", NULL);
  GError *error = NULL;
  check(loader != NULL, "GTK PNG loader is available");
  bool decoded = gdk_pixbuf_loader_write(loader, png_data, sizeof(png_data), &error);
  if (!decoded && error) fprintf(stderr, "PNG error: %s\n", error->message);
  if (error) { g_error_free(error); error = NULL; }
  bool closed = gdk_pixbuf_loader_close(loader, &error);
  if (error) { fprintf(stderr, "PNG close: %s\n", error->message); g_error_free(error); }
  check(decoded && closed && gdk_pixbuf_loader_get_pixbuf(loader) != NULL, "GTK decodes PNG while system zlib is linked");
  g_object_unref(loader);
  GtkWidget *window = gtk_window_new(GTK_WINDOW_TOPLEVEL);
  gtk_window_set_default_size(GTK_WINDOW(window), 480, 360);
  GtkWidget *scroll = gtk_scrolled_window_new(NULL, NULL);
  gtk_scrolled_window_set_policy(GTK_SCROLLED_WINDOW(scroll), GTK_POLICY_AUTOMATIC, GTK_POLICY_AUTOMATIC);
  gtk_container_add(GTK_CONTAINER(window), scroll);
  GtkWidget *text = gtk_text_view_new();
  gtk_container_add(GTK_CONTAINER(scroll), text);
  GString *content = g_string_new("");
  for (int i = 0; i < 200; ++i) g_string_append_printf(content, "Line %d: text for scrolling\n", i);
  gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text)), content->str, -1);
  g_string_free(content, TRUE);

  gtk_widget_show_all(window);
  flush_events();
  GtkWidget *bar = gtk_scrolled_window_get_vscrollbar(GTK_SCROLLED_WINDOW(scroll));
  check(GTK_WIDGET_VISIBLE(bar), "vertical scrollbar visible for long text");
  printf("Style: %s\n", G_OBJECT_TYPE_NAME(bar->style));
  GtkAdjustment *adjustment = gtk_range_get_adjustment(GTK_RANGE(bar));
  check(adjustment->upper > adjustment->page_size, "real scroll range retained");
  gint start = 0, end = 0;
  gtk_range_get_slider_range(GTK_RANGE(bar), &start, &end);
  check(end > start, "native thumb has nonzero hit area");
  // Render the theme's native slider over its trough and verify visible contrast.
  const int width = bar->allocation.width;
  const int height = bar->allocation.height;
  GdkPixmap *surface = gdk_pixmap_new(bar->window, width, height, -1);
  check(surface != NULL, "native slider drawing surface created");
  gtk_paint_box(bar->style, surface, GTK_STATE_NORMAL, GTK_SHADOW_IN,
                NULL, bar, "trough", 0, 0, width, height);
  GdkPixbuf *trough = gdk_pixbuf_get_from_drawable(NULL, surface, NULL,
                          0, 0, 0, 0, width, height);
  gtk_paint_slider(bar->style, surface, GTK_STATE_NORMAL, GTK_SHADOW_OUT,
                   NULL, bar, "slider", 0, start, width, end - start,
                   GTK_ORIENTATION_VERTICAL);
  GdkPixbuf *thumb = gdk_pixbuf_get_from_drawable(NULL, surface, NULL,
                          0, 0, 0, 0, width, height);
  check(trough != NULL && thumb != NULL, "theme slider pixels captured");
  bool contrast = false;
  const int channels = gdk_pixbuf_get_n_channels(thumb);
  for (int row = start; row < end; ++row) {
    const guchar *a = gdk_pixbuf_get_pixels(trough) + row * gdk_pixbuf_get_rowstride(trough);
    const guchar *b = gdk_pixbuf_get_pixels(thumb) + row * gdk_pixbuf_get_rowstride(thumb);
    for (int col = 0; col < width; ++col)
      if (memcmp(a + col * channels, b + col * channels, 3) != 0) contrast = true;
  }
  check(contrast, "theme paints a visible slider distinct from its trough");
  g_object_unref(trough);
  g_object_unref(thumb);
  g_object_unref(surface);
  // GtkRange uses its own input-only event window: local coordinates.
  double x = bar->allocation.width / 2;
  double y = (start + end) / 2;
  double before = adjustment->value;
  pointer_event(bar, GDK_BUTTON_PRESS, x, y);
  pointer_event(bar, GDK_MOTION_NOTIFY, x, y + 80);
  pointer_event(bar, GDK_BUTTON_RELEASE, x, y + 80);
  check(adjustment->value > before, "dragging the native thumb moves the text");
  double dragged = adjustment->value;
  GdkEvent *wheel = gdk_event_new(GDK_SCROLL);
  wheel->scroll.window = (GdkWindow *)g_object_ref(bar->window);
  wheel->scroll.direction = GDK_SCROLL_UP;
  gtk_widget_event(bar, wheel);
  gdk_event_free(wheel);
  flush_events();
  check(adjustment->value < dragged, "wheel scrolling still works");
  const char *image_path = getenv("NC_SCROLLBAR_SCREENSHOT");
  if (image_path) {
    GdkPixbuf *image = gdk_pixbuf_get_from_drawable(NULL, window->window, NULL, 0, 0, 0, 0, window->allocation.width, window->allocation.height);
    check(image != NULL, "window image captured");
    check(gdk_pixbuf_save(image, image_path, "png", NULL, NULL), "window image saved");
    g_object_unref(image);
  }
  gtk_text_buffer_set_text(gtk_text_view_get_buffer(GTK_TEXT_VIEW(text)), "Short note", -1);
  flush_events();
  check(!GTK_WIDGET_VISIBLE(bar), "automatic policy still hides scrollbar for short notes");
  gtk_widget_destroy(window);
  flush_events();
  return 0;
}
