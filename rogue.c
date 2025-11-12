#define _XOPEN_SOURCE 700
#define _POSIX_C_SOURCE 200112 
#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <signal.h>
#include <sys/mman.h>
#include <fcntl.h>
#include <string.h>
#include <semaphore.h>
#include "dungeon_info.h"
#include "dungeon_settings.h"

struct Dungeon* dungeon;
// Semaphore signal handler prototype
void stealing(int ); 
// Dungeon_signal handler
void lockpick(int );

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
    sa.sa_handler = lockpick;  // Point to handler function
    sa.sa_flags = 0;  

    // Signal handler set up and error check
    if (sigaction(SIGUSR1, &sa, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR1");
        return 1;
    }

    // Signal handling for semaphore
    struct sigaction sa2;
    sigemptyset(&sa2.sa_mask);  // Initialize the signal set to be empty
    sa2.sa_handler = stealing;  // Point to handler function
    sa2.sa_flags = 0;  

    // Signal Handler set up and erorr check
    if (sigaction(SIGUSR2, &sa2, NULL) == -1) {
        perror("Failed to setup signal handler for SIGUSR2");
        return 1;
    }

    while (dungeon->running) {
        pause();  // Wait for the signal to start lock picking
    }


    // Unmap dungeon and close shared memory
    munmap(dungeon, sizeof(struct Dungeon));
    close(shm_fd);
    return 0;
}

// Stealing implementation
void stealing(int sig) {
    if (sig == SEMAPHORE_SIGNAL){
        // Open both semaphores for use
        sem_t *lever1 = sem_open(dungeon_lever_one, 0);
        sem_t *lever2 = sem_open(dungeon_lever_two, 0);
        int current_treasure_index = 0;     // index to keep track of the trasure
        while (dungeon->running) {
            int val1, val2;
            // Grab the values of the semaphores, if theyre down proceed
            sem_getvalue(lever1, &val1);
            sem_getvalue(lever2, &val2);
            if (val1 == 0 && val2 == 0) {
                char new_treasure = dungeon->treasure[current_treasure_index];
                if (new_treasure != '\0' && strlen(dungeon->spoils) < 4) {
                    char to_add[2] = {new_treasure, '\0'}; // create a null-terminated string to use in strcat
                    strcat(dungeon->spoils, to_add);  // Add new treasure character to spoils
                    current_treasure_index++;  // Increment index to grab next treasure
                    sleep(1);  // Delay to prevent race conditions
                }

                if (strlen(dungeon->spoils) == 4) {
                    break;  // Exit once all treasure is collected
                }
            }

        }
        // Close semaphores
        sem_close(lever1);
        sem_close(lever2);   
    }
    
}
// Binary search but only works only working 80% the time. 
void lockpick(int sig) {
    if (sig == DUNGEON_SIGNAL) {
        float low = 0.0;
        float high = MAX_PICK_ANGLE;
        float mid;  // This is our guess number as well

        printf("Rogue starts picking the lock...\n");

        while (low <= high && dungeon->trap.locked) {

            mid = (low + high) / 2.0; // Calculate midpoint
            dungeon->rogue.pick = (int) mid;  // Cast to int since pick position is always a whole number
            //printf("Rogue guesses: %f (low: %f, high: %f)\n", mid, low, high); // Debug output 
            dungeon -> trap.direction = 't';    // Turning mechanism 

            usleep(TIME_BETWEEN_ROGUE_TICKS);  // Sleep using time between rogue tickets
            char direction = dungeon->trap.direction;  // Direction of the trap to check with binary appraoch

            if (direction == 'u') {
                low = mid + 0.1;  // Binary search upwards
                
            } 
            else if (direction == 'd') {
                high = mid - 0.1;  // Binary search down
                
            } 
            else if (direction == '-') {
                printf("Lock picked successfully at position %f.\n", mid);
                dungeon->trap.locked = false; // Update Lock status, redundant but I want it
                break;
            }
        }
    }
}

// // lockpick implementation
// void lockpick(int sig){
//     if (sig == DUNGEON_SIGNAL){
//         float guess = 50.0;
//         printf("Rogue starts picking the lock...\n");
        
//         while(dungeon->trap.locked){
//             dungeon->rogue.pick = guess;

//             usleep(TIME_BETWEEN_ROGUE_TICKS);
//             char direction = dungeon->trap.direction;
//             if (direction =='u'){
//                 guess = guess + 2 ;
//             }
//             else if (direction =='d'){
//                 guess = guess - 2;
//             }
//             else if (dungeon -> trap.direction == '-'){
//                 printf("Lock picked successfully at position %f.\n", guess);
//                 dungeon->trap.locked = false; // Update Lock status 
//                 break;
//             }
//         }
//     }
// }