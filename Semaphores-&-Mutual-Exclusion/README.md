# Semaphores and Mutual Exclusion

System V shared memory and semaphore exercises in C.

- `with-FORK/`: precedence coordination across child processes (`Precedence.c`, `Prog_Pj.c`); multiple producers and consumers (`main_prod_cons.c`, `Producer.c`, `Consumer.c`, `lib.h`).
- `without-FORK/`: independently launched producer–consumer (`ConsumerProducer.c`) and separate synchronization exercise (`Tp_G2_test.c`).
- `TP/`: dining philosophers (`TP.c`).

## Build on Linux

Compile each program separately using GCC (for example, `gcc -std=gnu11 -Wall -Wextra -o ConsumerProducer ConsumerProducer.c` from `without-FORK/`). In `with-FORK/`, compile the matching helper programs under their expected executable names before starting a parent program:

```sh
gcc -std=gnu11 -o Precedence Precedence.c
gcc -std=gnu11 -o Prog_Pj Prog_Pj.c
gcc -std=gnu11 -o main_prod_cons main_prod_cons.c
gcc -std=gnu11 -o Producer Producer.c
gcc -std=gnu11 -o Consumer Consumer.c
```

Run from the relevant exercise directory; independently launched partners must use the same working directory for their IPC key. Run only one example at a time because exercises can share IPC keys. The programs are educational and may leave IPC objects if interrupted; inspect your own objects with `ipcs` before cleaning them up. Compiled binaries and instructor handouts are not included.
