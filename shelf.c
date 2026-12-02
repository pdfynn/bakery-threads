#include <stdio.h>
#include <stdlib.h>
#include <pthread.h>
#include <unistd.h>
#include <string.h>
#include <errno.h>

#define SHELF_SIZE 5
#define NUM_CUSTOMERS 3
#define LOAVES_EACH 4
#define TOTAL_LOAVES (NUM_CUSTOMERS * LOAVES_EACH)

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;
pthread_cond_t shelf_has_space = PTHREAD_COND_INITIALIZER;
pthread_cond_t bread_ready = PTHREAD_COND_INITIALIZER;
int loaves = 0;

void *baker(void *arg){
  (void)arg;
  for(int i = 1; i<=TOTAL_LOAVES; i++){
    usleep(500000);
    pthread_mutex_lock(&lock);
    while(loaves == SHELF_SIZE){
      pthread_cond_wait(&shelf_has_space, &lock);
    }
    loaves++;
    pthread_cond_signal(&bread_ready);
    printf("Baker: put loaf %d on the shelf (shelf: %d)\n", i ,loaves);
    pthread_mutex_unlock(&lock);
  }
  printf("Baker: done baking\n");
  return NULL;
}

void *customer(void *arg){
  int id = *(int *)arg;
  for(int k = 1; k<=LOAVES_EACH; k++){
    pthread_mutex_lock(&lock);
    while(loaves == 0){
      pthread_cond_wait(&bread_ready, &lock);
    }
    loaves--;
    printf("Customer %d: took loaf %d of %d (shelf: %d)\n", id, k, LOAVES_EACH, loaves);
    pthread_cond_signal(&shelf_has_space);
    pthread_mutex_unlock(&lock);
    usleep(500000);
  }
  printf("Customer %d: full, going home\n", id);
  return NULL;
}


int main(int argc, char* argv[]) {
    int ids[NUM_CUSTOMERS];
    pthread_t cust_th[NUM_CUSTOMERS], baker_th;
    for (int i = 0; i<NUM_CUSTOMERS; i++){
      ids[i] = i+1;
      int c = pthread_create(&cust_th[i], NULL, customer, &ids[i]);
      if(c != 0)
        fprintf(stderr,"Failed to create customer thread: %s\n",strerror(c));
    }

    int b = pthread_create(&baker_th, NULL, baker, NULL);
    if(b != 0)
        fprintf(stderr,"Failed to create baker thread: %s\n",strerror(b));

    for (int i = 0; i < NUM_CUSTOMERS; i++){
        int cuj = pthread_join(cust_th[i], NULL);
        if(cuj != 0)
          fprintf(stderr,"Failed to join customer thread: %s\n",strerror(cuj));
    }
    int baj = pthread_join(baker_th, NULL);
    if(baj != 0)
       fprintf(stderr,"Failed to join baker thread: %s\n",strerror(baj));

    printf("Shop closed. Loaves left on shelf: %d\n", loaves);
    return 0;
}
