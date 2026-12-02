# Bakery Threads: a producer-consumer problem with pthread condition variables

A C program that simulates a bakery to practise thread synchronization with POSIX threads. One baker puts loaves on a shelf that holds at most 5, and three customers each take 4 loaves. The baker waits when the shelf is full and the customers wait when it is empty.

The program uses:

- `pthread_mutex_t`, which protects the shared shelf
- `pthread_cond_t`, which lets threads sleep until the shelf changes
- `pthread_cond_wait` and `pthread_cond_signal`

## Building and running

You need a C compiler, `make`, and a system with POSIX threads (Linux, macOS or WSL).

```sh
make shelf
./shelf
```

## How it works

There are two shared resources: the counter `loaves` (how many loaves are on the shelf right now) and the mutex that protects it. Two condition variables let each side wake the other:

| Condition variable | Waited on by | Waits while | Signalled by |
|---|---|---|---|
| `bread_ready` | customers | `loaves == 0` (shelf empty) | the baker, after adding a loaf |
| `shelf_has_space` | the baker | `loaves == SHELF_SIZE` (shelf full) | a customer, after taking a loaf |

The core pattern, used by both sides:

```c
pthread_mutex_lock(&lock);
while (loaves == 0)                        /* check the real condition */
    pthread_cond_wait(&bread_ready, &lock);
loaves--;                                  /* change the shared state */
pthread_cond_signal(&shelf_has_space);     /* wake the other side */
pthread_mutex_unlock(&lock);
```

The baker bakes `TOTAL_LOAVES = NUM_CUSTOMERS × LOAVES_EACH` (12) loaves, so every customer gets what it wants and the program ends with an empty shelf. The settings are at the top of `shelf.c`:

```c
#define SHELF_SIZE     5
#define NUM_CUSTOMERS  3
#define LOAVES_EACH    4
```

### Sample output

With a slow baker (0.5 s per loaf), the customers do most of the waiting and the shelf alternates between 1 and 0:

```
Baker: put loaf 1 on the shelf (shelf: 1)
Customer 1: took loaf 1 of 4 (shelf: 0)
Baker: put loaf 2 on the shelf (shelf: 1)
Customer 1: took loaf 2 of 4 (shelf: 0)
Baker: put loaf 3 on the shelf (shelf: 1)
Customer 3: took loaf 1 of 4 (shelf: 0)
...
Baker: put loaf 12 on the shelf (shelf: 1)
Baker: done baking
Customer 2: took loaf 4 of 4 (shelf: 0)
Customer 2: full, going home
Shop closed. Loaves left on shelf: 0
```

With a fast baker (`usleep(50000)`), the shelf fills to 5 and the baker has to wait on `shelf_has_space` until a customer takes a loaf.

## What I learned

- **A condition variable has no memory.** A signal sent while nobody is waiting is lost. The real condition lives in a shared variable (`loaves`), and a thread checks that variable before it decides to sleep.
- **Always wait inside a `while` loop, not an `if`.** Threads can wake up spuriously, or another customer can take the loaf first. The loop re-checks the condition after every wakeup, so the shelf can never go below 0.
- **`pthread_cond_wait` unlocks the mutex while sleeping and locks it again before returning.** That is what lets the other side change the shelf. It also means a woken thread cannot continue until whoever signalled it has unlocked the mutex.
- **Every `lock` needs a matching `unlock`.** C never unlocks automatically, not at the end of a loop iteration or when a function returns. A thread that returns while still holding the mutex leaves every other thread stuck.
- **One condition variable per reason to wait.** The baker and the customers wait for different things, so each gets its own condition variable and every signal reaches the right kind of thread.
- **`signal` versus `broadcast`.** `signal` wakes one waiting thread, which is right here because one new loaf feeds one customer and one free space helps one baker. `broadcast` wakes every waiting thread, for changes that matter to all of them.
- **Condition variables are not fair.** Which waiting thread is woken, and which one gets the mutex first, is up to the operating system, so one customer may get several loaves in a row.
- **Never sleep while holding the lock.** Baking and eating happen outside the critical section so other threads can run.
- **`sleep` is not synchronization.** The delays only make interesting interleavings likely, for demonstration. Correctness comes from the mutex, the shared variable and the `while` check, so the program must work in any thread order.
- **Error handling for pthreads.** The pthread functions return an error number instead of setting `errno`, so errors are reported with `strerror(rc)` on `stderr` rather than with `perror`.

## Next

- **Closing time:** shutting down cleanly when the baker bakes fewer loaves than the customers want, so no thread is left waiting forever.
