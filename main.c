#include <gtk/gtk.h>
#include "view/launcher_view.h"

int main(int argc, char *argv[]) {
    gdk_set_allowed_backends("x11");
    gtk_init(&argc, &argv);
    launcher_view_init("ui/launcher_completed.glade");
    return 0;
}