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
    int Mp;


    for(int i=0; i<5; i++){
        Mp= i; // Produce(Mp)

        P(semid, SEMPTY);
        P(semid, SIN);
        sh->T[sh->in] = Mp;
        printf("[PRODUCER %d] Deposited item %d at index %d\n", getpid(), Mp, sh->in);
        fflush(stdout);

        sh->in = (sh->in + 1) % N;

        V(semid, SIN);
        V(semid, SFULL);

    }

    printf("[PRODUCER %d] Finished producing.\n", getpid());
    fflush(stdout);

    shmdt((char *)sh);
    return 0;
}