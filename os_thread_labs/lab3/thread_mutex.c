#include <stdio.h>
#include <pthread.h>

long shared_counter = 0;
#define ITERATIONS 10000000L

pthread_mutex_t lock = PTHREAD_MUTEX_INITIALIZER;

void* worker(void* arg) {
    for (long i = 0; i < ITERATIONS; i++) {
        pthread_mutex_lock(&lock);
        shared_counter++;
        pthread_mutex_unlock(&lock);
    }
    return NULL;
}
// main函数与实验二完全相同
int main() {
    pthread_t t1, t2;
    pthread_create(&t1, NULL, worker, NULL);//1.&t1:保存新线程的标识 2.NULL指定线程的属性 3.新线程要运行的函数 4.NULL：传给线程函数的参数 
    pthread_create(&t2, NULL, worker, NULL);
    pthread_join(t1, NULL);
    pthread_join(t2, NULL);

    printf("Expected: %ld\n", ITERATIONS * 2);
    printf("Actual:   %ld\n", shared_counter);
    return 0;
}

