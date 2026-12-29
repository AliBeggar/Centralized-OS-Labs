#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>

#define N 10 // nbr of processes

#define mutex (N)
#define sready (N + 1)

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
struct shmid_ds shm_info;
int id_shm;
void *adr_shm;
// semaphores
int nb_sem = N + 2;
int id_sem;
union semun {
  int val;
  struct semid_ds *buf;
  unsigned short *array;
} arg;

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

static void wait_for_init(int id_sem) {
  struct semid_ds sem_info;
  arg.buf = &sem_info;
  int init = 0;
  while (!init) {
    if (semctl(id_sem, sready, IPC_STAT, arg) == -1) {
      if (errno == EINTR) {
        continue;
      }
      perror("semctl IPC_STAT");
      exit(1);
    }
    init = sem_info.sem_otime != 0;
    if (init) {
      break;
    }
    usleep(1000);
  }
  return;
}

int main(int argc, char *argv[]) {

  key = ftok(".", 67);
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
    perror("shmat failed!");
    exit(1);
  }
  shared_state *shared = adr_shm;
  // semaphores (only one process initializes them)
  id_sem = semget(key, nb_sem, IPC_CREAT | IPC_EXCL | 0666);
  if (id_sem == -1) {
    if (errno == EEXIST) {
      printf("Semaphores already created!\n");
      id_sem = semget(key, nb_sem, 0666);
      if (id_sem == -1) {
        perror("semget  failed!");
        exit(1);
      }
      wait_for_init(id_sem);
    } else {
      perror("semget failed!");
      exit(1);
    }
  } else {
    unsigned short initial_values[N + 2] = {0};
    initial_values[N - 1] = 1;
    initial_values[mutex] = 1;

    arg.array = initial_values;
    if (semctl(id_sem, 0, SETALL, arg) == -1) {
      perror("semctl SETALL");
      exit(1);
    }
    shared->cpt = 0;
    shared->v1 = 0;
    V(id_sem, sready);
  }

  // operations on v1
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
  if (j != 0)
    V(id_sem, j - 1);
  else {
    printf("Results of accessing to the variable v1:\n");
    for (int i = 0; i < N - 1; i++) {
      printf(
          "Access N°%d by the process with PID=%d with Rank=%d with v1=%ld\n",
          N - i, shared->access[i].pid, shared->access[i].rank,
          shared->access[i].val);
    }
  }
  // cleanup
  shmdt(adr_shm);
  if (shmctl(id_shm, IPC_STAT, &shm_info) == 0 && shm_info.shm_nattch == 0) {
    shmctl(id_shm, IPC_RMID, 0);
    semctl(id_sem, 0, IPC_RMID);
  }
  return 0;
}