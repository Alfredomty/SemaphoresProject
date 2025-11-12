#define _XOPEN_SOURCE 700
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <string.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <features.h>
#include <signal.h>
#include <semaphore.h>
#include "dungeon_info.h"
#include "dungeon_settings.h"

//GLOBAL DUNGEON variable
struct Dungeon* dungeon;

// Semaphore signal prototype
void hold_entrance(int);
// Dungeon signal protoype
void barbarian_attack(int sig);

int main(){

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
    sa.sa_handler = barbarian_attack;  // Point to handler function
    sa.sa_flags = 0;  

    // Signal handler set up and error check
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR1");
        return 1;
    }

    // Signal handling  for semaphore
    struct sigaction sa2;
    sigemptyset(&sa2.sa_mask);  // Initialize the signal set to be empty
    sa2.sa_handler = hold_entrance;  // Point to handler function
    sa2.sa_flags = 0;  

    // Signal Handler set up and erorr check
    if (sigaction(SIGUSR2, &sa2, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR2");
        return 1;
    }

    // Infinite loop
    while (true) {
        pause();  // Wait for signal
        sleep(SECONDS_TO_ATTACK);  // Wait defined seconds after receiving signal
    }

    // Clean up and close
    munmap(dungeon, sizeof(struct Dungeon));
    close(shm_fd);

    return 0;
}

// Hold_entrance implementation
void hold_entrance(int sig) {
    if (sig == SEMAPHORE_SIGNAL){
        sem_t *sem = sem_open(dungeon_lever_one, 0);  // Open semaphore Lever one
        printf("The barbarian uses his strong muscles to hold entrance...\n");    //Debug statment
        sem_wait(sem);  // Wait on semaphore
        while (true) {
           
            if (strlen(dungeon->spoils) == 4) {
                printf("Letting go of lever");
                sem_post(sem);  // Release the semaphore when done
                break;
            }
            sleep(1);
        }
        // Close semaphoe
        sem_close(sem);
    }
}

// barbarian_attack implementation
void barbarian_attack(int sig){
    if (sig == DUNGEON_SIGNAL) {
        printf("Signal received. Preparing for attack...\n");
        dungeon->barbarian.attack = dungeon->enemy.health;  // Copy enemy's health to barbarian's attack
        //printf("Attack value set to enemy's health: %d\n", dungeon->barbarian.attack);
    }
}
