// LIBRERIE 
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <errno.h>
#include "funzioni_file.h"

// DEFINIZIONE COLORI ANSI
#define MAX_FILENAME_LENGTH 100 
#define BUFFER_SIZE 1024       
#define RED     "\x1b[31m"
#define YELLOW  "\x1b[33m"
#define BLUE    "\x1b[34m"
#define CYAN    "\x1b[36m"
#define RESET   "\x1b[0m"

// Funzione per creare un file vuoto
void create_file() {
    char filename[MAX_FILENAME_LENGTH];
    printf(CYAN "Inserisci il nome del file da creare: " RESET);
    
    // Input sicuro
    if (fgets(filename, sizeof(filename), stdin) == NULL) return;
    filename[strcspn(filename, "\n")] = 0; 

    // Apre in modalità "w": crea se non esiste o lo svuota
    FILE *fp = fopen(filename, "w");
    if (fp != NULL) {
        printf(YELLOW "File '%s' creato con successo (vuoto).\n" RESET, filename);
        fclose(fp);
    } else {
        perror(RED "Errore nella creazione del file" RESET);
    }
}

// Funzione per scrivere/modificare un file (append)
void write_file() {
    char filename[MAX_FILENAME_LENGTH];
    char content[BUFFER_SIZE];
    
    printf(CYAN "Inserisci il nome del file su cui scrivere/modificare: " RESET);
    if (fgets(filename, sizeof(filename), stdin) == NULL) return;
    filename[strcspn(filename, "\n")] = 0; 

    // Apre in modalità "a" (append): aggiunge il nuovo contenuto alla fine
    FILE *fp = fopen(filename, "a");
    if (fp != NULL) {
        printf(YELLOW "\nScrivi il contenuto (digita 'FINE' su una riga per terminare):\n" RESET);
        
        while (1) {
            printf(CYAN "> " RESET);
            if (fgets(content, sizeof(content), stdin) == NULL) break;

            content[strcspn(content, "\n")] = 0; 

            if (strcmp(content, "FINE") == 0) break; // Condizione di uscita

            fprintf(fp, "%s\n", content); // Scrive il contenuto
        }

        printf(YELLOW "\nContenuto scritto nel file '%s' con successo.\n" RESET, filename);
        fclose(fp);
    } else {
        perror(RED "\nErrore nell'apertura del file per la scrittura" RESET);
    }
}

// Funzione per visualizzare il contenuto di un file
void view_file() {
    char filename[MAX_FILENAME_LENGTH];
    char buffer[BUFFER_SIZE];
    printf(CYAN "Inserisci il nome del file da visualizzare: " RESET);
    
    if (fgets(filename, sizeof(filename), stdin) == NULL) return;
    filename[strcspn(filename, "\n")] = 0; 

    // Apre in modalità "r" (read)
    FILE *fp = fopen(filename, "r");
    if (fp != NULL) {
        printf(BLUE "\n--- Contenuto di '%s' ---\n" RESET, filename);
        // Legge e stampa il file a blocchi
        while (fgets(buffer, sizeof(buffer), fp) != NULL) {
            printf("%s", buffer);
        }
        printf(BLUE "--- Fine Contenuto ---\n" RESET);
        fclose(fp);
    } else {
        perror(RED "Errore nell'apertura del file per la lettura" RESET);
    }
}