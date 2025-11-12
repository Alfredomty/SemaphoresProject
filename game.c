#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/mman.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <fcntl.h>
#include <signal.h>
#include <semaphore.h>
#include "dungeon_info.h"

void killChildren(pid_t barbarian_pid, pid_t wizard_pid, pid_t rogue_pid) {
    kill(barbarian_pid, SIGTERM);
    kill(wizard_pid, SIGTERM);
    kill(rogue_pid, SIGTERM);
}


int main() {

    // Opening shared memory
    int shm_fd = shm_open(dungeon_shm_name, O_CREAT | O_RDWR, 0666);
    if (shm_fd == -1) {
        perror("Failed to open shared memory");
        return 1;
    }

    // Truncating shared memory
    if (ftruncate(shm_fd, sizeof(struct Dungeon)) == -1) {
        perror("Failed to truncate shared memory");
        close(shm_fd);
        return 1;
    }

    // Initializing dungeon map
    struct Dungeon* dungeon = mmap(NULL, sizeof(struct Dungeon), PROT_READ | PROT_WRITE, MAP_SHARED, shm_fd, 0);
    if (dungeon == MAP_FAILED) {
        perror("Failed to map shared memory");
        close(shm_fd);
        return 1;
    }

    // Make sure dungeon is running
    dungeon->running = true;

    
    // Semaphore initialization
    sem_t *sem1 = sem_open(dungeon_lever_one, O_RDWR | O_CREAT, 0644, 1);
    sem_t *sem2 = sem_open(dungeon_lever_two, O_RDWR | O_CREAT, 0644, 1);

    // Semaphore check to make sure they opened 
    if (sem1 == SEM_FAILED || sem2 == SEM_FAILED) {
        perror("Failed to open semaphores");
        exit(1);
    }

    // Initialization of pid classes
    pid_t barbarian_pid, wizard_pid, rogue_pid;

    // Barbarian fork and executing
    if ((barbarian_pid = fork()) == 0) {
        execl("./barbarian", "barbarian", NULL);
        _exit(1);  // _exit in child to avoid flushing buffers
    }

    // Wizard fork and executing
    if ((wizard_pid = fork()) == 0) {
        execl("./wizard", "wizard", NULL);
        _exit(1);
    }

    // Rogue fork and executing
    if ((rogue_pid = fork()) == 0) {
        execl("./rogue", "rogue", NULL);
        _exit(1);
    }

    sleep(2);  // Small delay to ensure all children are ready

    

    // Run Dungeon
    RunDungeon(wizard_pid, rogue_pid, barbarian_pid);

    // Kill children to prevent any lingering processes
    killChildren(barbarian_pid, wizard_pid, rogue_pid);

    int status;
    while (wait(&status) > 0);

    // Close shared memory and unlink them
    munmap(dungeon, sizeof(struct Dungeon));
    close(shm_fd);
    shm_unlink(dungeon_shm_name);

    // Close semaphores
    sem_close(sem1);
    sem_close(sem2);

    // Unlink semaphores
    sem_unlink(dungeon_lever_one);
    sem_unlink(dungeon_lever_two);
    return 0;
}
