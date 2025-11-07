// process_parent.cpp
#include <bits/stdc++.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>
#include <signal.h>
#include <errno.h>

using namespace std;

struct Shared {
    int multiple;
    int counter;
};

int main() {
    // create shared memory
    int shmid = shmget(IPC_PRIVATE, sizeof(Shared), IPC_CREAT | 0666);
    if (shmid < 0) { perror("shmget"); return 1; }
    Shared* sh = (Shared*) shmat(shmid, nullptr, 0);
    if (sh == (void*)-1) { perror("shmat"); return 1; }

    // initialize
    sh->multiple = 3;
    sh->counter = 0;

    // create semaphore (1 semaphore)
    int semid = semget(IPC_PRIVATE, 1, IPC_CREAT | 0666);
    if (semid < 0) { perror("semget"); return 1; }
    // initialize to 1
    semctl(semid, 0, SETVAL, 1);

    pid_t pid = fork();
    if (pid < 0) { perror("fork"); return 1; }
    if (pid == 0) {
        // child — exec external program (process_child)
        // pass shmid and semid as argv
        char arg1[32], arg2[32];
        sprintf(arg1, "%d", shmid);
        sprintf(arg2, "%d", semid);
        execl("./process_child", "process_child", arg1, arg2, NULL);
        perror("execl"); _exit(1);
    } else {
        // parent
        // increment counter and print multiples of 'multiple'
        int cycles = 0;
        while (true) {
            // lock semaphore
            struct sembuf p = {0, -1, 0};
            semop(semid, &p, 1);

            sh->counter++;
            int c = sh->counter;
            int m = sh->multiple;

            // unlock
            struct sembuf v = {0, +1, 0};
            semop(semid, &v, 1);

            if (c % m == 0) {
                cout << "Parent: cycle " << cycles << " - " << c << " is multiple of " << m << endl;
            } else {
                cout << "Parent: cycle " << cycles << endl;
            }
            cycles++;
            usleep(200000); // slow down: 200ms
            if (c > 500) break;
        }

        // wait for child to finish
        waitpid(pid, NULL, 0);

        // cleanup
        shmdt(sh);
        shmctl(shmid, IPC_RMID, NULL);
        semctl(semid, 0, IPC_RMID);
    }
    return 0;
}
