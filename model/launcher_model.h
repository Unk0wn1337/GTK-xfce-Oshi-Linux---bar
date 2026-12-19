#ifndef LAUNCHER_MODEL_H
#define LAUNCHER_MODEL_H

typedef struct Launcher_List_Element {
    char * name;
    char * filepath;
    char * categories;
    struct Launcher_List_Element * next;
} Launcher_List_Element;

Launcher_List_Element * file_read();
Launcher_List_Element * sort_launcher_list(Launcher_List_Element * head);
void free_launcher_list(Launcher_List_Element * head);
void shutdown_system(void);
void restart_system(void);
void logout_system(void);
void open_home(void);
int has_category(const Launcher_List_Element *element, const char *category);
void launch_application(const char *filepath);

#endif

