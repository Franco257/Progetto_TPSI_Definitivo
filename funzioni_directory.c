// LIBRERIE 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <dirent.h>
#include <sys/stat.h>
#include <unistd.h>
#include <errno.h>
#include <limits.h>  // Per PATH_MAX (sicurezza per i percorsi)
#include "funzioni_directory.h" 

// DEFINIZIONE COLORI ANSI
#define MAX_FILENAME_LENGTH 100 
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

// Funzione per listare il contenuto della directory corrente
void list_directory(const char *path) {
    DIR *d;
    struct dirent *dir;
    struct stat file_stat;
    char full_path[PATH_MAX]; 

    d = opendir(path);
    if (d) {
        printf(CYAN "\nContenuto di: %s\n" RESET, path);
        while ((dir = readdir(d)) != NULL) {
            // Ignora le directory correnti e precedenti
            if (strcmp(dir->d_name, ".") == 0 || strcmp(dir->d_name, "..") == 0) continue;

            // Prepara il percorso completo
            if (snprintf(full_path, PATH_MAX, "%s/%s", path, dir->d_name) >= PATH_MAX) continue;

            // Ottiene le informazioni sul file
            if (stat(full_path, &file_stat) == 0) {
                if (S_ISDIR(file_stat.st_mode)) {
                    printf(BLUE "[DIR] %s\n" RESET, dir->d_name);
                } else if (S_ISREG(file_stat.st_mode)) {
                    printf(YELLOW "[FIL] %s (%ld bytes)\n" RESET, dir->d_name, (long)file_stat.st_size);
                } else {
                    printf("[ALT] %s\n", dir->d_name); 
                }
            }
        }
        closedir(d);
    } else {
        perror(RED "Impossibile aprire la directory" RESET);
    }
}

// Funzione per cambiare directory (cd)
void change_directory() {
    char dirname[PATH_MAX];
    printf(CYAN "Inserisci il nome della directory (o '..' per risalire): " RESET);
    
    // Input sicuro
    if (fgets(dirname, sizeof(dirname), stdin) == NULL) return;
    dirname[strcspn(dirname, "\n")] = 0; 

    // Tenta di cambiare la directory
    if (chdir(dirname) == 0) {
        char current_path[PATH_MAX];
        if (getcwd(current_path, sizeof(current_path)) != NULL) {
            printf(YELLOW "Directory cambiata con successo a: %s\n" RESET, current_path);
        }
    } else {
        perror(RED "Errore nel cambiare directory" RESET);
    }
}

// Funzione per creare una directory (mkdir)
void create_directory() {
    char dirname[MAX_FILENAME_LENGTH];
    printf(CYAN "Inserisci il nome della directory da creare: " RESET);
    
    // Input sicuro
    if (fgets(dirname, sizeof(dirname), stdin) == NULL) return;
    dirname[strcspn(dirname, "\n")] = 0; 

    // Crea la directory con permessi 0777 (lettura/scrittura/esecuzione per tutti)
    if (mkdir(dirname, 0777) == 0) {
        printf(GREEN "Directory '%s' creata con successo.\n" RESET, dirname);
    } else {
        perror(RED "Errore nella creazione della directory" RESET);
    }
}