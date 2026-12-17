#include <iostream>
#include <chrono>
#include <thread>
#include "ThreadPool.h"

void simpleTask(int num){
    std::this_thread::sleep_for(std::chrono::seconds(1));
    std::cout<<"Task "<<num<<" executed by thread"<<std::this_thread::get_id()<<std::endl;

}

int main(){
    ThreadPool pool(4);//创建一个包含4个线程的线程池

    //添加多个任务到线程池
    for(int i=0;i<10;++i){
        pool.enqueue(simpleTask,i);
    }

    std::this_thread::sleep_for(std::chrono::seconds(3));

    return 0;
}