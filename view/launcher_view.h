#ifndef LAUNCHER_VIEW_H
#define LAUNCHER_VIEW_H

#include <gtk/gtk.h>
#include "../model/launcher_model.h"

void launcher_view_init(const char *file_name);
void open_popover(GtkButton *button, gpointer data);
void shutdown_clicked(GtkButton *button, gpointer data);
void restart_clicked(GtkButton *button, gpointer data);
void logout_clicked(GtkButton *button, gpointer data);
void files_clicked(GtkButton *button, gpointer data);
void application_clicked(GtkButton *button, gpointer data);
void populate_menu(GtkWidget *container,Launcher_List_Element *head,const char *category1,const char *category2);
void load_css(void);

#endif