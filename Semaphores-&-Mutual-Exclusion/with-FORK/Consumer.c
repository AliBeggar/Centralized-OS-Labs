#include "lib.h"

#define SFULL 0
#define SEMPTY 1
#define SIN 2
#define SOUT 3

#define N 10 // maximal size of the shared buffer

// Struct to hold the shared buffer AND the pointers
typedef struct {
    int T[N];
    int in;
    int out;
} shared_t;

int main(){

    int shmid = shmget(ftok(".", 'M'), sizeof(shared_t), IPC_CREAT | 0666);
    int semid= semget( ftok(".", 'S'), 4, IPC_CREAT | 0666);

    if ( shmid == -1 || semid == -1 ){
        perror("error semget/shmget");
        exit(1);
    }

    shared_t *sh = (shared_t *) shmat(shmid, NULL, 0);
    int Mc;

    for(int i=0; i<5; i++){

        P(semid, SFULL);
        P(semid, SOUT);
        Mc= sh->T[sh->out];
        printf("[CONSUMER %d] Consumed item %d from index %d\n", getpid(), Mc, sh->out);
        fflush(stdout);

        sh->out = (sh->out + 1) % N;
        V(semid, SOUT);
        V(semid, SEMPTY);

        // Consome Mc
        sleep(2); // Simulate time taken to consume
    }

    printf("[CONSUMER %d] Finished consuming.\n", getpid());
    fflush(stdout);

    shmdt((char *)sh);
    return 0;
}