#ifndef LIB_H
#define LIB_H

#include <stdio.h>
#include <stdlib.h>
#include <unistd.h>
#include <sys/types.h>
#include <sys/ipc.h>
#include <sys/shm.h>
#include <sys/sem.h>
#include <sys/wait.h>
#include <time.h>


// Some C libraries do not declare union semun in <sys/sem.h>
union semun { // SEMaphore UNion
    int val; //  An integer used to set the semaphore's value (e.g., arg.val = 1).
    struct semid_ds *buf; //  Used to read metadata.
    unsigned short *array; // Used to set all semaphores at once.
};


static inline void P(int semid, int num)
{
    struct sembuf op = {(unsigned short)num, -1, 0};
    semop(semid, &op, 1);
}


static inline void V(int semid, int num)
{
    struct sembuf op = {(unsigned short)num, 1, 0};
    semop(semid, &op, 1);
}

#endif
