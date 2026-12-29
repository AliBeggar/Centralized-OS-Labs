#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <unistd.h>

#define N 6 // nbr of processes

#define mutex (N)

key_t key;

// info Pi about v1
typedef struct {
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
union semun {
  int val;
  struct semid_ds *buf;
  unsigned short *array;
} arg;

int main() {
  key = ftok("/home", 67);
  if (key == -1) {
    perror("ftok failed!");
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
    perror("shmat");
    exit(1);
  }

  // semaphores (only one process initializes them)
  id_sem = semget(key, nb_sem, IPC_CREAT | 0666);
  if (id_sem == -1) {
    perror("semget failed!");
    exit(1);
  }
  unsigned short initial_values[N + 1] = {0};
  initial_values[N - 1] = 1;
  initial_values[mutex] = 1;
  arg.array = initial_values;
  if (semctl(id_sem, 0, SETALL, arg) == -1) {
    perror("semctl SETALL");
    exit(1);
  }

  // operations on v1
  shared_state *shared = adr_shm;
  shared->v1 = 0;
  shared->cpt = 0;
  for (int i = 0; i < N; i++) {
    if (fork() == 0) {
      execlp("./Prog_Pj", "Prog_Pj", (char *)NULL);
      perror("exec failed!");
      exit(1);
    }
  }
  // print and cleanup
  while (wait(NULL) > 0);
  printf("Results of accessing to the variable v1:\n");
  for (int i = 0; i < N; i++) {
    printf("Access N°%d by the process with PID=%d with Rank=%d with v1=%ld\n",
           N - i, shared->access[i].pid, shared->access[i].rank,
           shared->access[i].val);
  }
  shmdt(adr_shm);
  shmctl(id_shm, IPC_RMID, 0);
  semctl(id_sem, 0, IPC_RMID);
  return 0;
}