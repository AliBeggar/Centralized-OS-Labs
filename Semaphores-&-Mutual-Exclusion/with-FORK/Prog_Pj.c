#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>

#define N 6 // nbr of processes

#define mutex (N)

key_t key;

// info Pi about v1
typedef struct info_v1 {
  int pid;
  int rank;
  int64_t val;
} info;
typedef struct {
  int64_t v1;
  int32_t cpt;
  info access[N];
} shared_state;

// shared memory
int size_shm = sizeof(shared_state);
int id_shm;
void *adr_shm;

// semaphores
int nb_sem = N + 1;
int id_sem;


void P(int semid, int sem_num) {
  struct sembuf op = {sem_num, -1, 0};
  while (semop(semid, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop P");
      exit(1);
    }
  }
}
void V(int semid, int sem_num) {
  struct sembuf op = {sem_num, 1, 0};
  while (semop(semid, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop V");
      exit(1);
    }
  }
}

int main() {

  key = ftok("/home", 67);
  if (key == -1) {
    perror("ftok");
    exit(1);
  }

  // shared memory
  id_shm = shmget(key, size_shm, IPC_CREAT | 0666);
  if (id_shm == -1) {
    perror("shmget failed!");
    exit(1);
  }
  adr_shm = shmat(id_shm, NULL, 0);
  if (adr_shm == (void *)-1) {
    perror("shmat failed!");
    exit(1);
  }

  // semaphores (only one process initializes them)
  id_sem = semget(key, nb_sem, 0666);
  if (id_sem == -1) {
      perror("semget failed!");
      exit(1);
  }
  // operations on v1
  shared_state *shared = adr_shm;
  int j;
  info elem;
  P(id_sem, mutex);
  j = shared->cpt;
  shared->cpt++;
  printf("Processs N°%d of PID=%d\n", j, getpid());
  V(id_sem, mutex);
  P(id_sem, j);
  shared->v1 += j;
  elem.pid = getpid();
  elem.rank = j;
  elem.val = shared->v1;
  shared->access[j] = elem;
  if (j != 0) V(id_sem, j - 1);
  // cleanup
  shmdt(adr_shm);
  exit(0);
}