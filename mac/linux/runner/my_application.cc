#include "my_application.h"

#include <flutter_linux/flutter_linux.h>
#ifdef GDK_WINDOWING_X11
#include <gdk/gdkx.h>
#endif

#include "flutter/generated_plugin_registrant.h"

// Ice text colours (lib/ui.dart, WatchyColors.dark / .light). The title bar background comes
// from Dart (WindowChrome in lib/desktop_menu.dart): the page background, or black in the player.
static const char* kIceDarkBg = "#0A0F16";
static const char* kIceDarkText = "#EEF4FA";
static const char* kIceDarkDim = "#A3B1C2";
static const char* kIceLightText = "#0A0F16";
static const char* kIceLightDim = "#3F4C5E";

// Shared with the macOS runner (MainFlutterWindow.swift): setTitleBar, toggleFullScreen.
static const char* kWindowChannel = "watchy/window";

struct _MyApplication {
  GtkApplication parent_instance;
  char** dart_entrypoint_arguments;
  GtkWindow* window;
  GtkCssProvider* css;
  FlMethodChannel* channel;
  gboolean fullscreen;
};

G_DEFINE_TYPE(MyApplication, my_application, GTK_TYPE_APPLICATION)

// Paints the header bar [bg] with Ice text for [dark], and asks GTK for the matching variant
// of the user's theme, so the window buttons stay readable.
static void apply_title_bar(MyApplication* self, const char* bg, gboolean dark) {
  const char* fg = dark ? kIceDarkText : kIceLightText;
  const char* dim = dark ? kIceDarkDim : kIceLightDim;
  g_autofree gchar* css = g_strdup_printf(
      "headerbar.watchy, headerbar.watchy:backdrop {"
      "  background: %s; color: %s; border: none; box-shadow: none;"
      "  min-height: 38px; padding: 0 6px; }"
      "headerbar.watchy .title { color: %s; font-weight: bold; }"
      "headerbar.watchy:backdrop .title { color: %s; }"
      "headerbar.watchy button.titlebutton { color: %s; background: none;"
      "  border: none; box-shadow: none; min-height: 24px; min-width: 24px; }"
      "headerbar.watchy button.titlebutton:hover { background: alpha(%s, 0.12); }"
      "window.watchy, window.watchy decoration { background: %s; }",
      bg, fg, fg, dim, fg, fg, bg);
  gtk_css_provider_load_from_data(self->css, css, -1, nullptr);
  g_object_set(gtk_settings_get_default(), "gtk-application-prefer-dark-theme",
               dark, nullptr);
}

static void toggle_fullscreen(MyApplication* self) {
  if (self->window == nullptr) return;
  if (self->fullscreen) {
    gtk_window_unfullscreen(self->window);
  } else {
    gtk_window_fullscreen(self->window);
  }
}

static void method_call_cb(FlMethodChannel* channel, FlMethodCall* call,
                           gpointer user_data) {
  MyApplication* self = MY_APPLICATION(user_data);
  g_autoptr(FlMethodResponse) response = nullptr;
  const gchar* method = fl_method_call_get_name(call);
  FlValue* args = fl_method_call_get_args(call);
  if (g_strcmp0(method, "setTitleBar") == 0 && args != nullptr &&
      fl_value_get_type(args) == FL_VALUE_TYPE_MAP) {
    FlValue* color = fl_value_lookup_string(args, "color");
    FlValue* dark = fl_value_lookup_string(args, "dark");
    if (color != nullptr && fl_value_get_type(color) == FL_VALUE_TYPE_INT) {
      const guint32 argb = static_cast<guint32>(fl_value_get_int(color));
      g_autofree gchar* bg = g_strdup_printf("#%06X", argb & 0xFFFFFF);
      apply_title_bar(self, bg,
                      dark != nullptr &&
                          fl_value_get_type(dark) == FL_VALUE_TYPE_BOOL &&
                          fl_value_get_bool(dark));
    }
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else if (g_strcmp0(method, "toggleFullScreen") == 0) {
    toggle_fullscreen(self);
    response = FL_METHOD_RESPONSE(fl_method_success_response_new(nullptr));
  } else {
    response = FL_METHOD_RESPONSE(fl_method_not_implemented_response_new());
  }
  fl_method_call_respond(call, response, nullptr);
}

// Ctrl+Q, Ctrl+W, F11 (the Linux twins of Cmd+Q, Cmd+W and the full-screen menu item on macOS).
static void quit_cb(GSimpleAction*, GVariant*, gpointer user_data) {
  MyApplication* self = MY_APPLICATION(user_data);
  if (self->window != nullptr) gtk_window_close(self->window);
}

static void fullscreen_cb(GSimpleAction*, GVariant*, gpointer user_data) {
  toggle_fullscreen(MY_APPLICATION(user_data));
}

static gboolean window_state_cb(GtkWidget*, GdkEventWindowState* event,
                                gpointer user_data) {
  MyApplication* self = MY_APPLICATION(user_data);
  self->fullscreen =
      (event->new_window_state & GDK_WINDOW_STATE_FULLSCREEN) != 0;
  return FALSE;
}

static void window_destroy_cb(GtkWidget*, gpointer user_data) {
  MyApplication* self = MY_APPLICATION(user_data);
  self->window = nullptr;
}

static const GActionEntry kActions[] = {
    {"quit", quit_cb, nullptr, nullptr, nullptr, {0}},
    {"close", quit_cb, nullptr, nullptr, nullptr, {0}},
    {"fullscreen", fullscreen_cb, nullptr, nullptr, nullptr, {0}},
};

// Called when first Flutter frame received.
static void first_frame_cb(MyApplication* self, FlView* view) {
  gtk_widget_show(gtk_widget_get_toplevel(GTK_WIDGET(view)));
}

// Implements GApplication::activate.
static void my_application_activate(GApplication* application) {
  MyApplication* self = MY_APPLICATION(application);
  // One window: opening Watchy again (dock, menu, terminal) brings it forward.
  if (self->window != nullptr) {
    gtk_window_present(self->window);
    return;
  }

  GtkWindow* window =
      GTK_WINDOW(gtk_application_window_new(GTK_APPLICATION(application)));
  self->window = window;
  g_signal_connect(window, "destroy", G_CALLBACK(window_destroy_cb), self);
  g_signal_connect(window, "window-state-event", G_CALLBACK(window_state_cb),
                   self);
  gtk_style_context_add_class(gtk_widget_get_style_context(GTK_WIDGET(window)),
                              "watchy");

  self->css = gtk_css_provider_new();
  gtk_style_context_add_provider_for_screen(
      gtk_window_get_screen(window), GTK_STYLE_PROVIDER(self->css),
      GTK_STYLE_PROVIDER_PRIORITY_APPLICATION);
  apply_title_bar(self, kIceDarkBg, TRUE);  // Until Dart reports the page colour.

  // Use an Ice header bar (client-side decorations) on GNOME and on Wayland, where
  // most compositors draw no title bar of their own. On X11 outside GNOME keep the
  // window manager's title bar, which suits tiling and other custom setups.
  gboolean use_header_bar = TRUE;
#ifdef GDK_WINDOWING_X11
  GdkScreen* screen = gtk_window_get_screen(window);
  if (GDK_IS_X11_SCREEN(screen)) {
    const gchar* wm_name = gdk_x11_screen_get_window_manager_name(screen);
    if (g_strcmp0(wm_name, "GNOME Shell") != 0) {
      use_header_bar = FALSE;
    }
  }
#endif
  if (use_header_bar) {
    GtkHeaderBar* header_bar = GTK_HEADER_BAR(gtk_header_bar_new());
    gtk_style_context_add_class(
        gtk_widget_get_style_context(GTK_WIDGET(header_bar)), "watchy");
    gtk_widget_show(GTK_WIDGET(header_bar));
    gtk_header_bar_set_title(header_bar, "Watchy");
    gtk_header_bar_set_show_close_button(header_bar, TRUE);
    gtk_window_set_titlebar(window, GTK_WIDGET(header_bar));
  }
  gtk_window_set_title(window, "Watchy");
  gtk_window_set_icon_name(window, APPLICATION_ID);

  // Opens 16:9 at 1280x720 (the desktop layout needs more than 1100 wide), centred,
  // and never larger than the monitor's work area. Below 600 wide the phone layout takes over.
  gint width = 1280, height = 720;
  GdkDisplay* display = gtk_widget_get_display(GTK_WIDGET(window));
  GdkMonitor* monitor = display != nullptr ? gdk_display_get_primary_monitor(display) : nullptr;
  if (monitor == nullptr && display != nullptr) monitor = gdk_display_get_monitor(display, 0);
  if (monitor != nullptr) {
    GdkRectangle work;
    gdk_monitor_get_workarea(monitor, &work);
    width = MIN(width, work.width);
    height = MIN(height, work.height - 48);  // room for the header bar
  }
  gtk_window_set_default_size(window, width, height);
  gtk_window_set_position(window, GTK_WIN_POS_CENTER);
  GdkGeometry hints = {};
  hints.min_width = 400;
  hints.min_height = 560;
  gtk_window_set_geometry_hints(window, nullptr, &hints, GDK_HINT_MIN_SIZE);

  g_action_map_add_action_entries(G_ACTION_MAP(window), kActions,
                                  G_N_ELEMENTS(kActions), self);

  g_autoptr(FlDartProject) project = fl_dart_project_new();
  fl_dart_project_set_dart_entrypoint_arguments(
      project, self->dart_entrypoint_arguments);

  FlView* view = fl_view_new(project);
  GdkRGBA background_color;
  // Ice background, so the window never flashes black before the first frame.
  gdk_rgba_parse(&background_color, kIceDarkBg);
  fl_view_set_background_color(view, &background_color);
  gtk_widget_show(GTK_WIDGET(view));
  gtk_container_add(GTK_CONTAINER(window), GTK_WIDGET(view));

  // Show the window when Flutter renders.
  // Requires the view to be realized so we can start rendering.
  g_signal_connect_swapped(view, "first-frame", G_CALLBACK(first_frame_cb),
                           self);
  gtk_widget_realize(GTK_WIDGET(view));

  fl_register_plugins(FL_PLUGIN_REGISTRY(view));

  FlEngine* engine = fl_view_get_engine(view);
  g_autoptr(FlStandardMethodCodec) codec = fl_standard_method_codec_new();
  self->channel =
      fl_method_channel_new(fl_engine_get_binary_messenger(engine),
                            kWindowChannel, FL_METHOD_CODEC(codec));
  fl_method_channel_set_method_call_handler(self->channel, method_call_cb,
                                            self, nullptr);

  gtk_widget_grab_focus(GTK_WIDGET(view));
}

// Implements GApplication::local_command_line.
static gboolean my_application_local_command_line(GApplication* application,
                                                  gchar*** arguments,
                                                  int* exit_status) {
  MyApplication* self = MY_APPLICATION(application);
  // Strip out the first argument as it is the binary name.
  self->dart_entrypoint_arguments = g_strdupv(*arguments + 1);

  g_autoptr(GError) error = nullptr;
  if (!g_application_register(application, nullptr, &error)) {
    g_warning("Failed to register: %s", error->message);
    *exit_status = 1;
    return TRUE;
  }

  // If Watchy is already running this asks that instance to show its window, then exits.
  g_application_activate(application);
  *exit_status = 0;

  return TRUE;
}

// Implements GApplication::startup.
static void my_application_startup(GApplication* application) {
  G_APPLICATION_CLASS(my_application_parent_class)->startup(application);

  static const char* const quit[] = {"<Control>q", nullptr};
  static const char* const close[] = {"<Control>w", nullptr};
  static const char* const fullscreen[] = {"F11", nullptr};
  GtkApplication* app = GTK_APPLICATION(application);
  gtk_application_set_accels_for_action(app, "win.quit", quit);
  gtk_application_set_accels_for_action(app, "win.close", close);
  gtk_application_set_accels_for_action(app, "win.fullscreen", fullscreen);
}

// Implements GApplication::shutdown.
static void my_application_shutdown(GApplication* application) {
  G_APPLICATION_CLASS(my_application_parent_class)->shutdown(application);
}

// Implements GObject::dispose.
static void my_application_dispose(GObject* object) {
  MyApplication* self = MY_APPLICATION(object);
  g_clear_pointer(&self->dart_entrypoint_arguments, g_strfreev);
  g_clear_object(&self->channel);
  g_clear_object(&self->css);
  G_OBJECT_CLASS(my_application_parent_class)->dispose(object);
}

static void my_application_class_init(MyApplicationClass* klass) {
  G_APPLICATION_CLASS(klass)->activate = my_application_activate;
  G_APPLICATION_CLASS(klass)->local_command_line =
      my_application_local_command_line;
  G_APPLICATION_CLASS(klass)->startup = my_application_startup;
  G_APPLICATION_CLASS(klass)->shutdown = my_application_shutdown;
  G_OBJECT_CLASS(klass)->dispose = my_application_dispose;
}

static void my_application_init(MyApplication* self) {}

MyApplication* my_application_new() {
  // Set the program name to the application ID, which helps various systems
  // like GTK and desktop environments map this running application to its
  // corresponding .desktop file (me.watchy.watchy.desktop). On Wayland this is
  // the app_id, on X11 the WM_CLASS.
  g_set_prgname(APPLICATION_ID);

  // Unique: a second launch hands over to the running instance (see activate).
  return MY_APPLICATION(g_object_new(my_application_get_type(),
                                     "application-id", APPLICATION_ID, "flags",
                                     static_cast<GApplicationFlags>(0),
                                     nullptr));
}
