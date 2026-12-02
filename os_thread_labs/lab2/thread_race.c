#include <stdio.h> 
#include <pthread.h>

long shared_counter=0;
#define ITERATIONS 10000000

void* worker(void* arg){
    for(long i=0;i<ITERATIONS;i++){
        shared_counter++;//非原子操作：读取-修改-写入
    }
    return NULL;
}

int main(){
    pthread_t t1,t2;
    pthread_create(&t1,NULL,worker,NULL);
    pthread_create(&t2,NULL,worker,NULL);
    pthread_join(t1,NULL);
    pthread_join(t2,NULL);

    printf("Expected: %ld\n",ITERATIONS*2);
    printf("Actual:   %ld\n",shared_counter);
    return 0;
}
