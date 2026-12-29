//  Multiple Producers and Multiple Consumers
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

    int shmid= shmget( ftok(".", 'M'), sizeof(shared_t), IPC_CREAT | 0666 );
    int semid= semget( ftok(".", 'S'), 4, IPC_CREAT | 0666);

    if ( shmid == -1 || semid == -1 ){
        perror("error semget/shmget");
        exit(1);
    }

    // Attach to initialize the shared variables
    shared_t *sh = (shared_t *) shmat(shmid, NULL, 0);
    sh->in = 0;
    sh->out = 0;
    shmdt((char *)sh);


    // Initialize the Semaphores
    union semun arg;
    arg.val= 0;
    semctl(semid, SFULL, SETVAL, arg );

    arg.val= N;
    semctl(semid, SEMPTY, SETVAL, arg );

    arg.val= 1;
    semctl(semid, SIN, SETVAL, arg );

    arg.val = 1; // FIXED: sout must be 1
    semctl(semid, SOUT, SETVAL, arg );

    // Create producers and consumers

    pid_t pid;

    for(int i=0 ; i<9;  i++){

        pid= fork(); // create a child

        if(pid == -1){
                perror("error creating a producer");
                exit(2);
        }

        if (pid == 0) { // Child
            if(i % 2 == 0) {
                execlp("./Producer", "Producer", NULL);
                perror("execlp Producer");
                exit(3);
            } else {
                execlp("./Consumer", "Consumer", NULL);
                perror("execlp Consumer");
                exit(3);
            }
        }


    }


    while(wait(NULL)!=-1); // wait for all children

    shmctl(shmid,IPC_RMID,0);
    semctl(semid,0,IPC_RMID,0);

    return 0;
}