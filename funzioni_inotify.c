// LIBRERIE
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <sys/inotify.h>
#include <limits.h>   
#include <signal.h>   // Per gestione del segnale Ctrl+C
#include <poll.h>     // Per monitorare l'I/O in modo non bloccante
#include "funzioni_inotify.h"

// DEFINIZIONE COLORI ANSI
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define MAGENTA "\x1b[35m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

// COSTANTI INOTIFY
#define EVENT_SIZE (sizeof(struct inotify_event))
// Buffer sufficiente per leggere circa 1024 eventi inotify
#define INOTIFY_EVENT_BUF_LEN (1024 * (EVENT_SIZE + NAME_MAX + 1)) 

// Associa il watch descriptor (wd) al percorso completo
typedef struct WatchNode {
    int wd;
    char path[PATH_MAX];
    struct WatchNode *next;
} WatchNode;

// Variabili globali per lo stato del monitoraggio
static WatchNode *watch_list = NULL;
static volatile sig_atomic_t stop_monitoring = 0; 
static int global_inotify_fd = -1; 

// Aggiunge un watch descriptor e il suo percorso alla lista
void aggiungi_watch(int wd, const char *path) {
    WatchNode *n = malloc(sizeof(WatchNode));
    if (!n) { perror(RED "Errore allocazione WatchNode" RESET); return; }
    n->wd = wd;
    strncpy(n->path, path, PATH_MAX - 1);
    n->path[PATH_MAX - 1] = '\0';
    n->next = watch_list;
    watch_list = n;
}

// Trova il percorso associato a un wd dato
const char* trova_path(int wd) {
    for (WatchNode *n = watch_list; n; n = n->next)
        if (n->wd == wd) return n->path;
    return NULL;
}

// Libera tutta la memoria allocata e rimuove i watch dal kernel
void libera_watch_list(int fd) {
    WatchNode *current = watch_list;
    WatchNode *next;

    while (current) {
        next = current->next;
        // Rimuove l'osservazione dal kernel (ignora errori se wd è già rimosso)
        inotify_rm_watch(fd, current->wd); 
        free(current);
        current = next;
    }
    watch_list = NULL;
}

// Intercetta SIGINT (Ctrl+C) e imposta il flag di interruzione
void gestisci_ctrl_c(int sig) {
    if (sig == SIGINT) {
        printf(MAGENTA "\nSegnale SIGINT ricevuto. Interruzione monitoraggio...\n" RESET);
        stop_monitoring = 1; 
    }
}

// Aggiunge un watch alla directory e a tutte le sue sottodirectory
void aggiungi_watch_ricorsivo(int fd, const char *dir_path) {
    DIR *d;
    struct dirent *dir;
    char sub_path[PATH_MAX];
    struct stat st;

    // 1. Aggiunge il watch alla directory corrente
    int wd = inotify_add_watch(fd, dir_path, IN_CREATE | IN_DELETE | IN_CLOSE_WRITE | IN_MOVED_FROM | IN_MOVED_TO | IN_ATTRIB | IN_DELETE_SELF | IN_MOVE_SELF);

    if (wd < 0) {
        if (errno != EACCES) { 
             fprintf(stderr, RED "  [-] Errore: %s su %s\n" RESET, strerror(errno), dir_path);
        }
    } else {
        aggiungi_watch(wd, dir_path);
        printf(GREEN "  [+] Aggiunto watch: %s\n" RESET, dir_path);
    }
    
    // 2. Itera sul contenuto della directory
    d = opendir(dir_path);
    if (!d) return;

    while ((dir = readdir(d)) != NULL) {
        if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0) continue;

        // Crea il percorso completo
        if (snprintf(sub_path, PATH_MAX, "%s/%s", dir_path, dir->d_name) >= PATH_MAX) {
            fprintf(stderr, RED "AVVISO: Percorso troppo lungo: %s\n" RESET, dir->d_name);
            continue;
        }

        // 3. Controlla se è una directory e chiama ricorsivamente
        if (lstat(sub_path, &st) == 0 && S_ISDIR(st.st_mode)) {
            aggiungi_watch_ricorsivo(fd, sub_path);
        }
    }

    closedir(d);
}

// FUNZIONE DI MONITORAGGIO PRINCIPALE 
void monitor_changes(void) {
    char target_path[PATH_MAX];
    char buffer[INOTIFY_EVENT_BUF_LEN];
    ssize_t len;
    struct pollfd pfd;

    // 1. Inizializza la gestione di Ctrl+C
    if (signal(SIGINT, gestisci_ctrl_c) == SIG_ERR) return;

    printf(CYAN "Inserisci il percorso della directory da monitorare ('.' per la corrente): " RESET);
    if (fgets(target_path, sizeof(target_path), stdin) == NULL) {
        signal(SIGINT, SIG_DFL);
        return;
    }
    target_path[strcspn(target_path, "\n")] = 0; 
    
    // 2. Inizializza inotify in modalità NON-BLOCCANTE (per poll e Ctrl+C)
    global_inotify_fd = inotify_init1(IN_NONBLOCK); 
    if (global_inotify_fd < 0) {
        perror(RED "Errore in inotify_init" RESET);
        signal(SIGINT, SIG_DFL);
        return;
    }

    // 3. Avvia il monitoraggio ricorsivo
    printf(YELLOW "\n--- Avvio monitoraggio ricorsivo di: %s ---\n" RESET, target_path);
    aggiungi_watch_ricorsivo(global_inotify_fd, target_path);
    printf(YELLOW "--- Monitoraggio avviato (Ctrl+C per terminare) ---\n\n" RESET);

    // 4. Configura poll
    pfd.fd = global_inotify_fd;
    pfd.events = POLLIN;

    // 5. CICLO PRINCIPALE DI MONITORAGGIO
    while (!stop_monitoring) {
        // Attende che l'I/O sia pronto per la lettura (o timeout di 100ms)
        int ret = poll(&pfd, 1, 100); 

        if (ret < 0) {
            if (errno == EINTR) continue; 
            perror(RED "Errore in poll" RESET);
            break;
        }
        if (ret == 0) continue; 

        // Legge gli eventi
        len = read(global_inotify_fd, buffer, INOTIFY_EVENT_BUF_LEN);
        if (len < 0) {
            if (errno == EINTR) continue;
            perror(RED "Errore nella lettura degli eventi inotify" RESET);
            break;
        }

        // Processa uno o più eventi letti
        int i = 0;
        while (i < len) {
            struct inotify_event *event = (struct inotify_event *) &buffer[i];
            const char *path = trova_path(event->wd);
            const char *event_path = path ? path : RED "Sconosciuto" RESET;

            char filename[NAME_MAX + 1] = "";
            if (event->len) strncpy(filename, event->name, NAME_MAX);

            printf(MAGENTA "[EVENTO in %s", event_path);
            if (event->len) printf("/%s", filename);
            printf("]: " RESET);
            
            if (event->mask & IN_CREATE) {
                printf(GREEN "Creato");
                if (event->mask & IN_ISDIR) {
                    // Aggiunge la nuova directory al monitoraggio
                    char new_dir[PATH_MAX];
                    if (path && snprintf(new_dir, PATH_MAX, "%s/%s", path, filename) < PATH_MAX) {
                        aggiungi_watch_ricorsivo(global_inotify_fd, new_dir);
                    }
                    printf(" Directory\n" RESET);
                } else {
                    printf(" File\n" RESET);
                }
            } else if (event->mask & IN_DELETE) {
                printf(RED "Eliminato");
                if (event->mask & IN_ISDIR) printf(" Directory\n" RESET);
                else printf(" File\n" RESET);
            } else if (event->mask & IN_CLOSE_WRITE) {
                printf(BLUE "Scritto/Chiuso File\n" RESET);
            } else if (event->mask & IN_MOVED_FROM) {
                printf(YELLOW "Spostato (da)\n" RESET);
            } else if (event->mask & IN_MOVED_TO) {
                printf(YELLOW "Spostato (a)\n" RESET);
            } else if (event->mask & IN_ATTRIB) {
                printf(BLUE "Attributi modificati\n" RESET);
            } else if (event->mask & IN_DELETE_SELF || event->mask & IN_MOVE_SELF) {
                printf(RED "Directory monitorata eliminata/spostata. Watch rimosso.\n" RESET);
            } else {
                printf("Altro evento (maschera: %x)\n" RESET, event->mask);
            }

            i += EVENT_SIZE + event->len;
        }
        
        // CORREZIONE FONDAMENTALE: Forza l'output sullo schermo subito dopo l'evento
        if (len > 0) {
            fflush(stdout); 
        }
    }

    // 6. Pulizia finale
    printf(MAGENTA "\nAvvio pulizia risorse inotify...\n" RESET);
    libera_watch_list(global_inotify_fd);
    close(global_inotify_fd);
    
    signal(SIGINT, SIG_DFL); 
    printf(YELLOW "Monitoraggio terminato.\n" RESET);
}