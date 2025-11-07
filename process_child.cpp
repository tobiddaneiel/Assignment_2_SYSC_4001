// process_child.cpp
#include <bits/stdc++.h>
#include <sys/types.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <unistd.h>

using namespace std;
struct Shared { int multiple; int counter; };

int main(int argc, char** argv) {
    if (argc < 3) { cerr << "usage: process_child <shmid> <semid>\n"; return 1; }
    int shmid = atoi(argv[1]);
    int semid = atoi(argv[2]);

    Shared* sh = (Shared*) shmat(shmid, nullptr, 0);
    if (sh == (void*)-1) { perror("shmat"); return 1; }

    while (true) {
        // read counter with semaphore protection
        struct sembuf p = {0, -1, 0};
        semop(semid, &p, 1);
        int c = sh->counter;
        int m = sh->multiple;
        // now unlock
        struct sembuf v = {0, +1, 0};
        semop(semid, &v, 1);

        if (c > 100) {
            // start decrementing
            sh->counter--;
            int newc = sh->counter;
            if (newc % m == 0) {
                cout << "Child: counter " << newc << " is multiple of " << m << endl;
            } else {
                cout << "Child: counter " << newc << endl;
            }
            usleep(300000); // 300ms
        } else {
            // wait 100ms before checking again
            usleep(100000);
        }
        if (sh->counter < -500 || sh->counter > 500) {
            cout << "Child: terminating (counter " << sh->counter << ")\n";
            break;
        }
    }

    shmdt(sh);
    return 0;
}
