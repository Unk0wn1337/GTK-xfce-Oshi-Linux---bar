#include "launcher_model.h"
#include <stdio.h>
#include <gio/gio.h>
#include <gio/gdesktopappinfo.h>
#include <stdlib.h>

Launcher_List_Element * file_read() {
    Launcher_List_Element * launcher_list = NULL;
    GList * applications = g_app_info_get_all();
    for (GList * item = applications; item != NULL; item = item->next){
        GAppInfo * app = G_APP_INFO(item->data);
        if (G_IS_DESKTOP_APP_INFO(app) && g_app_info_should_show(app)) {
            Launcher_List_Element * new;
            new = (Launcher_List_Element*) malloc(sizeof(Launcher_List_Element));
            new->name = g_strdup(g_app_info_get_name(app));
            new->filepath = g_strdup(g_desktop_app_info_get_filename(G_DESKTOP_APP_INFO(app)));
            new->categories = g_strdup(g_desktop_app_info_get_categories(G_DESKTOP_APP_INFO(app)));
            new->next = launcher_list;
            launcher_list = new;
        }
    }
    g_list_free_full(applications,g_object_unref);
    return sort_launcher_list(launcher_list);
}

Launcher_List_Element * sort_launcher_list(Launcher_List_Element * head) {
    Launcher_List_Element * sorted = NULL;

    while (head != NULL) {
        Launcher_List_Element * current = head;
        head = head->next;
        if (sorted == NULL ||
            g_utf8_collate(current->name, sorted->name) < 0) {
            current->next = sorted;
            sorted = current;
            } else {
                Launcher_List_Element * move = sorted;
                while (move->next != NULL && g_utf8_collate(move->next->name, current->name) <= 0) {
                    move = move->next;
                 }
                current->next = move->next;
                move->next = current;
            }
    }
    return sorted;
}
void shutdown_system(void) {
    system("systemctl poweroff");
}

void restart_system(void) {
    system("systemctl reboot");
}

void logout_system(void) {
    system("lxsession-logout");
}

void open_home(void) {
    GError *error = NULL;

    gchar *uri = g_filename_to_uri(
        g_get_home_dir(),
        NULL,
        &error
    );

    if (uri == NULL) {
        g_error_free(error);
        return;
    }

    if (!g_app_info_launch_default_for_uri(uri, NULL, &error)) {
        g_error_free(error);
    }

    g_free(uri);
}

int has_category(const Launcher_List_Element *element,
                 const char *category) {

    if (element == NULL || element->categories == NULL) {
        return 0;
    }

    gchar **categories = g_strsplit(element->categories, ";", -1);

    int found = g_strv_contains( (const gchar * const *) categories, category);

    g_strfreev(categories);

    return found;
}

void launch_application(const char *filepath) {
    if (filepath == NULL) {
        return;
    }

    GDesktopAppInfo * app = g_desktop_app_info_new_from_filename(filepath);

    if (app == NULL) {
        return;
    }

    GError *error = NULL;

    if (!g_app_info_launch(G_APP_INFO(app),
                           NULL,
                           NULL,
                           &error)) {

        g_printerr("%s\n", error->message);
        g_error_free(error);
                           }

    g_object_unref(app);
}


void free_launcher_list(Launcher_List_Element * head) {
    Launcher_List_Element * move = head;
    while (move != NULL) {
        Launcher_List_Element * tempt = move->next;
        g_free(move->name);
        g_free(move->filepath);
        g_free(move->categories);
        free(move);
        move = tempt;
    }
}