// LIBRERIE 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <time.h>
#include <errno.h>
#include <limits.h> 
#include "funzioni_directory_file.h"

// DEFINIZIONE COLORI ANSI
#define MAX_FILENAME_LENGTH 100 
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define CYAN    "\x1b[36m"
#define YELLOW  "\x1b[33m"
#define RESET   "\x1b[0m"

// Funzione per eliminare un file o una directory vuota (rm/rmdir)
void delete_item() {
    char item_name[MAX_FILENAME_LENGTH];
    printf(CYAN "Inserisci il nome del file o della directory vuota da eliminare: " RESET);
    
    if (fgets(item_name, sizeof(item_name), stdin) == NULL) return;
    item_name[strcspn(item_name, "\n")] = 0; 

    struct stat file_stat;
    // Usa lstat per ottenere informazioni
    if (lstat(item_name, &file_stat) == 0) {
        if (S_ISDIR(file_stat.st_mode)) {
            // Se directory, usa rmdir (solo se vuota)
            if (rmdir(item_name) == 0) {
                printf(GREEN "Directory '%s' eliminata con successo.\n" RESET, item_name);
            } else {
                perror(RED "Errore nell'eliminazione della directory (assicurati che sia vuota)" RESET);
            }
        } else {
            // Se file, usa remove
            if (remove(item_name) == 0) {
                printf(GREEN "Elemento '%s' eliminato con successo.\n" RESET, item_name);
            } else {
                perror(RED "Errore nell'eliminazione dell'elemento" RESET);
            }
        }
    } else {
        perror(RED "L'elemento non esiste" RESET);
    }
}

// Funzione per visualizzare informazioni su file/directory (stat)
void show_file_info() {
    char item_name[MAX_FILENAME_LENGTH];
    printf(CYAN "Inserisci il nome del file o della directory: " RESET);
    
    if (fgets(item_name, sizeof(item_name), stdin) == NULL) return;
    item_name[strcspn(item_name, "\n")] = 0; 

    struct stat file_stat;
    // Usa lstat
    if (lstat(item_name, &file_stat) == 0) {
        printf(YELLOW "\nInformazioni su '%s':\n" RESET, item_name);
        printf(CYAN "  Dimensione: " RESET "%ld bytes\n", (long)file_stat.st_size);
        
        printf(CYAN "  Tipo: " RESET);
        if (S_ISREG(file_stat.st_mode)) {
            printf(GREEN "File regolare\n" RESET);
        } else if (S_ISDIR(file_stat.st_mode)) {
            printf(GREEN "Directory\n" RESET);
        } else if (S_ISLNK(file_stat.st_mode)) {
            printf(GREEN "Link Simbolico\n" RESET);
        } else {
            printf("Altro\n");
        }
        
        // Stampa i permessi in notazione ottale
        printf(CYAN "  Permessi (Octal): " RESET "%o\n", file_stat.st_mode & 0777);
        // Stampa l'ultima modifica convertendo il timestamp
        printf(CYAN "  Ultima modifica: " RESET "%s", ctime(&file_stat.st_mtime));
        
    } else {
        perror(RED "Errore nel recuperare le informazioni" RESET);
    }
}