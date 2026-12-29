#include <errno.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <sys/ipc.h>
#include <sys/sem.h>
#include <sys/shm.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

#define N 2  // nbr of philosophers
#define Pn 4 // number of iteration
#define mutex (N)

key_t key;

// semaphores
int nb_sem = N + 1;
int id_sem;
union semun {
  int val;
  struct semid_ds *buf;
  unsigned short *array;
} arg;

// P and V
void P(int semid, int sem_num) {
  struct sembuf op = {sem_num, -1, 0};
  while (semop(semid, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop P\n");
      exit(1);
    }
  }
}
void V(int semid, int sem_num) {
  struct sembuf op = {sem_num, 1, 0};
  while (semop(semid, &op, 1) == -1) {
    if (errno != EINTR) {
      perror("semop V\n");
      exit(1);
    }
  }
}

int rand_range(int min, int max) { return min + rand() % (max - min + 1); }

void Philosopher_Routine(int id) {
  srand(time(NULL) ^ getpid());
  sleep(rand_range(0, 2));
  for (int i = 1; i <= Pn; i++) {
    int think_time = rand_range(1, 3);
    printf("[Phil %d] Thinking for %d s...\n", id, think_time);
    sleep(think_time);
    printf("[Phil %d ] Hungry, trying to pick up LEFT fork\n", id);
    P(id_sem, id);
    printf("[Phil %d] Picked up LEFT fork. Trying RIGHT fork %d\n", id,
           (id + 1) % N); // right fork
    usleep(500000);
    P(id_sem, (id + 1) % N);
    int eat_time = rand_range(2, 4);
    printf("[Phil %d Acquired both forks. EATING for  %d s...\n", id, eat_time);
    sleep(eat_time);
    V(id_sem, id);
    V(id_sem, (id + 1) % N);
    return;
  }

  printf("[Phil %d Completed all %d  cycles. Exiting.\n", id, Pn);
  return;
}
int main() {

  key = ftok("/home", 67);
  if (key == -1) {
    perror("ftok failed!\n");
    exit(1);
  }

  // semaphores (only one process initializes them)
  id_sem = semget(key, nb_sem, IPC_CREAT | 0666);
  if (id_sem == -1) {
    perror("semget failed!\n");
    exit(1);
  }
  unsigned short initial_values[nb_sem];
  for (int i = 0; i < nb_sem; i++) {
    initial_values[i] = 1;
  }
  arg.array = initial_values;
  if (semctl(id_sem, 0, SETALL, arg) == -1) {
    perror("semctl SETALL\n");
    exit(1);
  }

  // philosophers communication
  for (int i = 0; i < N; i++) {
    if (fork() == 0) {
      Philosopher_Routine(i);
      exit(0);
    }
  }
  // wait for children and cleanup
  while (wait(NULL) > 0)
    ;
  semctl(id_sem, 0, IPC_RMID);
  return 0;
}
