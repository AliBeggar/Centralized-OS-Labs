#include <errno.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <unistd.h>

#define N 10         // number of slots in the buffer
#define SLOT_SIZE 32 // bytes per slot
#define NB_MSG 25    // total messages (> N)
#define sfull 0
#define sempty 1
#define sready 2

key_t key;

// shared memory
int size_shm = N * SLOT_SIZE;
struct shmid_ds shm_info;
int id_shm;
void *adr_shm;
// semaphores
int nb_sem = 3;
int id_sem;
union semun {
  int val;
  struct semid_ds *buf;
  unsigned short *array;
} arg;

void P(int id_sem, int sem_num) {
  struct sembuf op = {sem_num, -1, 0};
  while (semop(id_sem, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop P");
      exit(1);
    }
  }
}
void V(int id_sem, int sem_num) {
  struct sembuf op = {sem_num, 1, 0};
  while (semop(id_sem, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop V");
      exit(1);
    }
  }
}

int main(int argc, char *argv[]) {
  if (argc != 2 ||
      (strcmp(argv[1], "producer") != 0 && strcmp(argv[1], "consumer") != 0)) {
    fprintf(stderr, "Usage: %s producer|consumer\n", argv[0]);
    exit(1);
  }
  int is_producer = (strcmp(argv[1], "producer") == 0);

  key = ftok(".", 67);
  if (key == -1) {
    perror("ftok");
    exit(1);
  }

  // shared memory
  id_shm = shmget(key, size_shm, IPC_CREAT | 0666);
  if (id_shm == -1) {
    perror("shmget");
    exit(1);
  }
  adr_shm = shmat(id_shm, NULL, 0);
  if (adr_shm == (void *)-1) {
    perror("shmat");
    exit(1);
  }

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
      P(id_sem, sready);
      V(id_sem, sready);
    } else {
      perror("semget failed!");
      exit(1);
    }
  } else {
    unsigned short initial_values[3] = {0};
    initial_values[1] = N;
    arg.array = initial_values;
    if (semctl(id_sem, 0, SETALL, arg) == -1) {
      perror("semctl SETALL");
      exit(1);
    }
    V(id_sem, sready);
  }

  // communication (circular buffer)
  char *mem = (char *)adr_shm;

  if (is_producer) {
    int in = 0;
    for (int i = 0; i < NB_MSG; i++) {
      P(id_sem, sempty);
      snprintf(mem + in * SLOT_SIZE, SLOT_SIZE, "message %d", i);
      printf("[producer] slot %d <- message %d\n", in, i);
      in = (in + 1) % N;
      V(id_sem, sfull);
    }
  } else {
    int out = 0;
    for (int i = 0; i < NB_MSG; i++) {
      P(id_sem, sfull);
      printf("[consumer] slot %d -> %s\n", out, mem + out * SLOT_SIZE);
      out = (out + 1) % N;
      V(id_sem, sempty);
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