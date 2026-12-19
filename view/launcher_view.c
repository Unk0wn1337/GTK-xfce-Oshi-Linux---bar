#include "launcher_view.h"
#include <gtk/gtk.h>
#include "../model/launcher_model.h"

#define ANIMATION_DURATION 300000
#define HIDE_DELAY 500000
#define FRAME_INTERVAL 33
#define EDGE_WIDTH 3
#define PANEL_HEIGHT 36
#define LAUNCHER_WIDTH 70

typedef struct Launcher_State {
    GtkWidget *window;
    GtkWidget *power_popover;
    GtkWidget *programming_popover;
    GtkWidget *music_popover;
    GtkWidget *internet_popover;

    GdkRectangle geometry;

    gboolean visible;
    gboolean animating;

    gint64 last_hover;
    gint64 animation_start;

    gint start_x;
    gint target_x;
    gint current_x;

} Launcher_State;

static void menu_item_clicked(GtkMenuItem *item, gpointer data) {
    gtk_button_clicked(GTK_BUTTON(data));
}

static void menu_destroyed(GtkWidget *menu, gpointer data) {
    g_object_set_data(G_OBJECT(data), "active-menu", NULL);
}

static gboolean is_menu_open(GtkWidget *popover) {
    GtkWidget *menu = g_object_get_data(
        G_OBJECT(popover),
        "active-menu"
    );

    return menu != NULL && gtk_widget_get_visible(menu);
}

void open_popover(GtkButton *button, gpointer data) {
    GtkWidget *popover = GTK_WIDGET(data);

    GtkWidget *old_menu = g_object_get_data(
        G_OBJECT(popover),
        "active-menu"
    );

    if (old_menu != NULL) {
        gtk_widget_destroy(old_menu);
    }

    GtkWidget *container =
        gtk_bin_get_child(GTK_BIN(popover));

    if (container == NULL) {
        return;
    }

    GtkWidget *menu = gtk_menu_new();

    gtk_menu_attach_to_widget(
        GTK_MENU(menu),
        GTK_WIDGET(button),
        NULL
    );

    GList *children =
        gtk_container_get_children(GTK_CONTAINER(container));

    for (GList *move = children;
         move != NULL;
         move = move->next) {

        GtkWidget *child = GTK_WIDGET(move->data);

        if (GTK_IS_BUTTON(child)) {

            const gchar *label =
                gtk_button_get_label(GTK_BUTTON(child));

            GtkWidget *item =
                gtk_menu_item_new_with_label(
                    label ? label : ""
                );

            gtk_menu_shell_append(
                GTK_MENU_SHELL(menu),
                item
            );

            g_signal_connect(
                item,
                "activate",
                G_CALLBACK(menu_item_clicked),
                child
            );
        }
    }

    g_list_free(children);

    GList *items =
        gtk_container_get_children(GTK_CONTAINER(menu));

    if (items == NULL) {

        GtkWidget *empty_item =
            gtk_menu_item_new_with_label(
                "No applications installed"
            );

        gtk_widget_set_sensitive(empty_item, FALSE);

        gtk_menu_shell_append(
            GTK_MENU_SHELL(menu),
            empty_item
        );
    }

    g_list_free(items);

    g_object_set_data(
        G_OBJECT(popover),
        "active-menu",
        menu
    );

    g_signal_connect(
        menu,
        "destroy",
        G_CALLBACK(menu_destroyed),
        popover
    );

    g_signal_connect(
        menu,
        "selection-done",
        G_CALLBACK(gtk_widget_destroy),
        NULL
    );

    gtk_widget_show_all(menu);

    GdkEvent *event = gtk_get_current_event();

    gtk_menu_popup_at_widget(
        GTK_MENU(menu),
        GTK_WIDGET(button),
        GDK_GRAVITY_NORTH_EAST,
        GDK_GRAVITY_NORTH_WEST,
        event
    );

    if (event != NULL) {
        gdk_event_free(event);
    }
}

void shutdown_clicked(GtkButton *button, gpointer data) {
    shutdown_system();
}

void restart_clicked(GtkButton *button, gpointer data) {
    restart_system();
}

void logout_clicked(GtkButton *button, gpointer data) {
    logout_system();
}

void files_clicked(GtkButton *button, gpointer data) {
    open_home();
}

void application_clicked(GtkButton *button, gpointer data) {
    const char *filepath = data;

    launch_application(filepath);
}

void populate_menu(GtkWidget *container,
                   Launcher_List_Element *head,
                   const char *category1,
                   const char *category2) {

    Launcher_List_Element *move = head;

    while (move != NULL) {

        if (has_category(move, category1) ||
            (category2 != NULL &&
             has_category(move, category2))) {

            GtkWidget *button =
                gtk_button_new_with_label(move->name);

            gtk_box_pack_start(
                GTK_BOX(container),
                button,
                FALSE,
                FALSE,
                0
            );

            g_signal_connect(
                button,
                "clicked",
                G_CALLBACK(application_clicked),
                move->filepath
            );
        }

        move = move->next;
    }
}

void load_css(void) {
    GtkCssProvider *provider = gtk_css_provider_new();
    GError *error = NULL;

    if (!gtk_css_provider_load_from_path(
            provider,
            "style/crimson.css",
            &error)) {

        g_printerr("%s\n", error->message);
        g_error_free(error);
        g_object_unref(provider);

        return;
    }

    gtk_style_context_add_provider_for_screen(
        gdk_screen_get_default(),
        GTK_STYLE_PROVIDER(provider),
        GTK_STYLE_PROVIDER_PRIORITY_APPLICATION
    );

    g_object_unref(provider);
}

static void animate_launcher(Launcher_State *state,
                             gint target_x) {

    state->start_x = state->current_x;
    state->target_x = target_x;
    state->animation_start = g_get_monotonic_time();
    state->animating = TRUE;
}

static gboolean update_launcher_visibility(gpointer data) {

    Launcher_State *state = data;

    GdkDisplay *display =
        gtk_widget_get_display(state->window);

    GdkSeat *seat =
        gdk_display_get_default_seat(display);

    if (seat == NULL) {
        return G_SOURCE_CONTINUE;
    }

    GdkDevice *pointer =
        gdk_seat_get_pointer(seat);

    if (pointer == NULL) {
        return G_SOURCE_CONTINUE;
    }

    gint x, y;

    gdk_device_get_position(
        pointer,
        NULL,
        &x,
        &y
    );

    gint width, height;

    gtk_window_get_size(
        GTK_WINDOW(state->window),
        &width,
        &height
    );

    gint64 now = g_get_monotonic_time();

    gboolean popover_open =
        is_menu_open(state->power_popover) ||
        is_menu_open(state->programming_popover) ||
        is_menu_open(state->music_popover) ||
        is_menu_open(state->internet_popover);

    gint hover_width = MAX(
        EDGE_WIDTH,
        state->current_x + width - state->geometry.x
    );

    gboolean inside_launcher =
        x >= state->geometry.x &&
        x < state->geometry.x + hover_width &&
        y >= state->geometry.y + PANEL_HEIGHT &&
        y < state->geometry.y + state->geometry.height;

    if (inside_launcher || popover_open) {

        state->last_hover = now;

        if (!state->visible) {

            state->visible = TRUE;

            animate_launcher(
                state,
                state->geometry.x
            );
        }

    } else if (state->visible &&
               now - state->last_hover >= HIDE_DELAY) {

        state->visible = FALSE;

        animate_launcher(
            state,
            state->geometry.x - width + EDGE_WIDTH
        );
    }

    if (state->animating) {

        double progress =
            (now - state->animation_start) /
            (double) ANIMATION_DURATION;

        if (progress >= 1.0) {
            progress = 1.0;
            state->animating = FALSE;
        }

        if (progress < 0.0) {
            progress = 0.0;
        }

        double inverse = 1.0 - progress;

        double easing =
            1.0 - inverse * inverse * inverse;

        gint next_x =
            state->start_x +
            (gint)((state->target_x - state->start_x)
                   * easing);

        if (!state->animating) {
            next_x = state->target_x;
        }

        if (next_x != state->current_x) {

            state->current_x = next_x;

            gtk_window_move(
                GTK_WINDOW(state->window),
                state->current_x,
                state->geometry.y + PANEL_HEIGHT
            );
        }
    }

    return G_SOURCE_CONTINUE;
}

void launcher_view_init(const char *file_name) {

    GtkBuilder *builder = gtk_builder_new();
    GError *error = NULL;

    if (!gtk_builder_add_from_file(builder, file_name, &error)) {

        g_printerr("%s\n", error->message);
        g_error_free(error);
        g_object_unref(builder);

        return;
    }

    GtkWidget *window = GTK_WIDGET(
        gtk_builder_get_object(builder, "main_window")
    );

    GtkWidget *launcher_container = GTK_WIDGET(
        gtk_builder_get_object(builder, "launcher_container")
    );

    GtkWidget *power_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "power_id")
    );

    GtkWidget *power_popover = GTK_WIDGET(
        gtk_builder_get_object(builder, "power_popover")
    );

    GtkWidget *shutdown_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "shutdown_id")
    );

    GtkWidget *restart_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "restart_id")
    );

    GtkWidget *logout_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "logout_id")
    );

    GtkWidget *files_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "files_id")
    );

    GtkWidget *programming_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "programming_id")
    );

    GtkWidget *programming_popover = GTK_WIDGET(
        gtk_builder_get_object(builder, "programming_popover")
    );

    GtkWidget *programming_container = GTK_WIDGET(
        gtk_builder_get_object(builder, "programming_container")
    );

    GtkWidget *music_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "music_id")
    );

    GtkWidget *music_popover = GTK_WIDGET(
        gtk_builder_get_object(builder, "music_popover")
    );

    GtkWidget *music_container = GTK_WIDGET(
        gtk_builder_get_object(builder, "music_container")
    );

    GtkWidget *internet_button = GTK_WIDGET(
        gtk_builder_get_object(builder, "internet_id")
    );

    GtkWidget *internet_popover = GTK_WIDGET(
        gtk_builder_get_object(builder, "internet_popover")
    );

    GtkWidget *internet_container = GTK_WIDGET(
        gtk_builder_get_object(builder, "internet_container")
    );

    if (!window ||
        !launcher_container ||
        !power_button ||
        !power_popover ||
        !shutdown_button ||
        !restart_button ||
        !logout_button ||
        !files_button ||
        !programming_button ||
        !programming_popover ||
        !programming_container ||
        !music_button ||
        !music_popover ||
        !music_container ||
        !internet_button ||
        !internet_popover ||
        !internet_container) {

        g_printerr("One or more widgets could not be loaded!\n");
        g_object_unref(builder);

        return;
    }

    gtk_widget_set_name(
        window,
        "main_window"
    );

    gtk_widget_set_name(
        launcher_container,
        "launcher_container"
    );

    load_css();

    Launcher_List_Element *launcher_list = file_read();

    populate_menu(
        programming_container,
        launcher_list,
        "Development",
        "IDE"
    );

    populate_menu(
        music_container,
        launcher_list,
        "Audio",
        "Music"
    );

    populate_menu(
        internet_container,
        launcher_list,
        "WebBrowser",
        NULL
    );

    g_signal_connect(
        power_button,
        "clicked",
        G_CALLBACK(open_popover),
        power_popover
    );

    g_signal_connect(
        files_button,
        "clicked",
        G_CALLBACK(files_clicked),
        NULL
    );

    g_signal_connect(
        programming_button,
        "clicked",
        G_CALLBACK(open_popover),
        programming_popover
    );

    g_signal_connect(
        music_button,
        "clicked",
        G_CALLBACK(open_popover),
        music_popover
    );

    g_signal_connect(
        internet_button,
        "clicked",
        G_CALLBACK(open_popover),
        internet_popover
    );

    g_signal_connect(
        shutdown_button,
        "clicked",
        G_CALLBACK(shutdown_clicked),
        NULL
    );

    g_signal_connect(
        restart_button,
        "clicked",
        G_CALLBACK(restart_clicked),
        NULL
    );

    g_signal_connect(
        logout_button,
        "clicked",
        G_CALLBACK(logout_clicked),
        NULL
    );

    g_signal_connect(
        window,
        "destroy",
        G_CALLBACK(gtk_main_quit),
        NULL
    );

    GdkDisplay *display =
        gtk_widget_get_display(window);

    GdkMonitor *monitor =
        gdk_display_get_primary_monitor(display);

    if (monitor == NULL) {
        monitor = gdk_display_get_monitor(display, 0);
    }

    if (monitor == NULL) {

        g_printerr("Monitor not found!\n");

        free_launcher_list(launcher_list);
        g_object_unref(builder);

        return;
    }

    GdkRectangle geometry;

    gdk_monitor_get_geometry(
        monitor,
        &geometry
    );

    gtk_window_set_decorated(
        GTK_WINDOW(window),
        FALSE
    );

    gtk_window_set_resizable(
        GTK_WINDOW(window),
        FALSE
    );

    gtk_window_set_type_hint(
        GTK_WINDOW(window),
        GDK_WINDOW_TYPE_HINT_DOCK
    );

    gtk_window_set_keep_above(
        GTK_WINDOW(window),
        TRUE
    );

    gtk_window_set_skip_taskbar_hint(
        GTK_WINDOW(window),
        TRUE
    );

    gtk_window_set_skip_pager_hint(
        GTK_WINDOW(window),
        TRUE
    );

    gtk_window_set_default_size(
        GTK_WINDOW(window),
        LAUNCHER_WIDTH,
        geometry.height - PANEL_HEIGHT
    );

    gtk_window_set_position(
        GTK_WINDOW(window),
        GTK_WIN_POS_NONE
    );

    gtk_window_move(
        GTK_WINDOW(window),
        geometry.x,
        geometry.y + PANEL_HEIGHT
    );

    gtk_window_stick(
        GTK_WINDOW(window)
    );

    Launcher_State state = {
        .window = window,
        .power_popover = power_popover,
        .programming_popover = programming_popover,
        .music_popover = music_popover,
        .internet_popover = internet_popover,
        .geometry = geometry,
        .visible = TRUE,
        .animating = FALSE,
        .last_hover = g_get_monotonic_time(),
        .animation_start = 0,
        .start_x = geometry.x,
        .target_x = geometry.x,
        .current_x = geometry.x
    };

    gtk_widget_show_all(window);

    gtk_widget_hide(power_popover);
    gtk_widget_hide(programming_popover);
    gtk_widget_hide(music_popover);
    gtk_widget_hide(internet_popover);

    guint timer_id = 0;

    if (g_strcmp0(
            G_OBJECT_TYPE_NAME(display),
            "GdkX11Display") == 0) {

        timer_id = g_timeout_add(
            FRAME_INTERVAL,
            update_launcher_visibility,
            &state
        );
    }

    g_print("Launcher initialized successfully!\n");

    gtk_main();

    if (timer_id != 0) {
        g_source_remove(timer_id);
    }

    GtkWidget *popovers[] = {
        power_popover,
        programming_popover,
        music_popover,
        internet_popover
    };

    for (guint i = 0; i < G_N_ELEMENTS(popovers); i++) {

        GtkWidget *menu = g_object_get_data(
            G_OBJECT(popovers[i]),
            "active-menu"
        );

        if (menu != NULL) {
            gtk_widget_destroy(menu);
        }
    }

    g_object_unref(builder);

    free_launcher_list(launcher_list);
}