#define _XOPEN_SOURCE 700
#include <ctype.h>
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <signal.h>
#include <semaphore.h>
#include "dungeon_info.h"
#include "dungeon_settings.h"

struct Dungeon* dungeon;

// Semaphore signal prototype
void hold_entrance(int);
// Cipher decoder prototype
void decode_cipher(char *, int );
// Dungeon signal handler
void spell_handler(int);

int main() {
    // Open shared memory
    int shm_fd = shm_open(dungeon_shm_name, O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("Failed to open shared memory");
        exit(1);
    }
    
    // Dungeon Map and check
    dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (dungeon == MAP_FAILED) {
        perror("Failed to map shared memory");
        close(shm_fd);
        exit(1);
    }
    
    // Signal handlng for DUNGEON_SIGNAL
    struct sigaction sa;
    sigemptyset(&sa.sa_mask);  // Initialize the signal set to be empty
    sa.sa_handler = spell_handler;  // Point to handler function
    sa.sa_flags = 0;  

    // Signal handler set up and error check
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR1");
        return 1;
    }

    // Signal handling for semaphore
    struct sigaction sa2;
    sigemptyset(&sa2.sa_mask);  // Initialize the signal set to be empty
    sa2.sa_handler = hold_entrance;  // Point to handler function
    sa2.sa_flags = 0;  

    // Signal Handler set up and erorr check
    if (sigaction(SIGUSR2, &sa2, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR2");
        return 1;
    }

    while (dungeon->running) {
        pause();  // Wait for signals
        sleep(SECONDS_TO_GUESS_BARRIER); // Sleep for determined amount of time 
    }

    // Unmap and close the shared memory
    munmap(dungeon, sizeof(struct Dungeon));
    close(shm_fd);

    return 0;
}

// hold_entrance implementation
void hold_entrance(int sig) {
    if (sig == SEMAPHORE_SIGNAL){
        sem_t *sem = sem_open(dungeon_lever_two, 0);  // Open semaphore Lever one
        printf("The wizard casts Mage Hand to hold entrance...\n");    //Debug statment
        sem_wait(sem);  // Wait on semaphore, decreasing count to zero
        
        while (true) {

            if (strlen(dungeon->spoils) == 4) {
                sem_post(sem);  // Release the semaphore when done
                break;
            }
            sleep(1);
        }
        // Close semaphore
        sem_close(sem);
    }
}

// decode_cipher implementation
void decode_cipher(char *input, int shift) {
    int length = strlen(input);
    for (int i = 1; i < length; i++) {  // Start from 1 to skip the first character used as shift key
        if (input[i] >= 'a' && input[i] <= 'z') {
            input[i] = 'a' + (input[i] - 'a' - shift + 26) % 26;  // Decode lowercase letters
        } else if (input[i] >= 'A' && input[i] <= 'Z') {
            input[i] = 'A' + (input[i] - 'A' - shift + 26) % 26;  // Decode uppercase letters
        }
    }
}

// Dungeon signal implementation
void spell_handler(int sig) {
    if (sig == DUNGEON_SIGNAL) {
        printf("Signal received. Starting decoding process.\n");
        if (dungeon->barrier.spell[0] != '\0') {
            int shift = (int)(dungeon->barrier.spell[0]) % 26;  // Shift ASCI% 26
            //printf("Using shift key: %c, ASCII: %d, which gives shift: %d.\n", dungeon->barrier.spell[0], (int)dungeon->barrier.spell[0], shift);

            char buffer[SPELL_BUFFER_SIZE];
            strncpy(buffer, dungeon->barrier.spell, SPELL_BUFFER_SIZE);  // Copy whole spell including the first character
            buffer[SPELL_BUFFER_SIZE - 1] = '\0';  // Ensure null termination
            
            // Run decoder
            decode_cipher(buffer, shift);
            strncpy(dungeon->wizard.spell, buffer + 1, SPELL_BUFFER_SIZE - 1);  // Exclude the first character
            //printf("Decoded spell: %s\n", dungeon->wizard.spell);
        }
    }
}