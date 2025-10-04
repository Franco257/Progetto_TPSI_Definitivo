// Funzione per monitorare modifiche di una directory usando inotify
void monitor_changes(void);

// Aggiunge un nuovo watch alla lista
void aggiungi_watch(int wd, const char *path);

// Trova il percorso associato a un watch descriptor
const char* trova_path(int wd);

// Libera tutta la memoria della lista e rimuove i watch attivi
void libera_watch_list(int inotify_fd);

// Gestisce il segnale SIGINT (Ctrl+C)
void gestisci_ctrl_c(int sig);

// Aggiunge ricorsivamente tutte le sottocartelle a inotify
void aggiungi_watch_ricorsivo(int fd, const char *dir_path);