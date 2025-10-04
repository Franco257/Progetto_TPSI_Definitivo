// LIBRERIE 
#include <stdio.h> 
#include <stdlib.h> 
#include <string.h> 
#include <unistd.h> 
#include <limits.h>  // Per la massima lunghezza dei percorsi (PATH_MAX)

#include "funzioni_directory_file.h" 
#include "funzioni_directory.h" 
#include "funzioni_file.h"
#include "funzioni_inotify.h" 
#include "nomi.h"

// DEFINIZIONE COLORI ANSI
#define RED     "\x1b[31m"
#define GREEN   "\x1b[32m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define MAGENTA "\x1b[35m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

// Prototipi delle funzioni locali
void print_menu();
void clear_screen();

int main() {
    
    // Prototipo funzione per stampare il nome di Francesco su git
    franco257();

    // Prototipo funzione per stampare il nome di Piero su git
    pieropollicino();
    
    int choice; 
    char initial_path[PATH_MAX];

    // Ottiene la directory corrente all'avvio
    if (getcwd(initial_path, sizeof(initial_path)) == NULL) {
        perror(RED "Errore nell'ottenere la directory iniziale" RESET);
        return 1;
    }

    printf(YELLOW "\nProgramma avviato nella directory: %s\n" RESET, initial_path);

    do {
        print_menu();
        printf(CYAN "Scegli un'opzione: " RESET);

        // Gestione input sicura per la scelta del menu (usa fgets invece di scanf)
        char input[10];
        if (fgets(input, sizeof(input), stdin) == NULL) {
            choice = 0; // Esci in caso di errore di lettura
        } else {
            input[strcspn(input, "\n")] = 0; // Rimuove il newline
            if (sscanf(input, "%d", &choice) != 1) { 
                choice = -1; 
            }
        }

        // Logica principale del menu
        switch (choice) {
            case 1:
                list_directory("."); 
                break;
            case 2:
                change_directory(); 
                break;
            case 3:
                create_file(); 
                break;
            case 4:
                write_file(); 
                break;
            case 5:
                view_file(); 
                break;
            case 6:
                delete_item(); 
                break;
            case 7:
                create_directory(); 
                break;
            case 8:
                show_file_info(); 
                break;
            case 9:
                monitor_changes(); // Avvia il monitoraggio ricorsivo con inotify
                break;
            case 10:
                clear_screen(); 
                break;
            case 0:
                printf(YELLOW "Uscita dal programma.\n\n" RESET);
                break;
            default:
                printf(RED "Opzione non valida. Riprova.\n" RESET);
                break;
        }
    } while (choice != 0); 

    return 0; 
}

// Stampa le opzioni del menu
void print_menu() { 
    printf(BLUE "\n--- Gestore File ---\n" RESET); 
    printf(GREEN "1.  Lista Contenuto \n" RESET); 
    printf(GREEN "2.  Cambia Directory \n" RESET); 
    printf(GREEN "3.  Crea File \n" RESET); 
    printf(GREEN "4.  Scrivi/Modifica File \n" RESET); 
    printf(GREEN "5.  Visualizza Contenuto File \n" RESET); 
    printf(GREEN "6.  Elimina File/Directory Vuota \n" RESET); 
    printf(GREEN "7.  Crea Directory \n" RESET); 
    printf(GREEN "8.  Informazioni File/Directory \n" RESET); 
    printf(GREEN "9.  Monitora Modifiche (Ricorsivo) \n" RESET); 
    printf(GREEN "10. Pulisci Schermo\n" RESET);
    printf(GREEN "0.  Uscita Del Programma\n" RESET);
    printf(BLUE "-----------------------------\n" RESET);
}

// Pulisce il terminale
void clear_screen() { 
    printf("\033[2J\033[H"); 
}