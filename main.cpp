#include "miniThreadPool.hpp"
#include <iostream>
#include <thread>
#include <chrono>

// 测试代码
int main() {
    // 创建4个工作线程的线程池
    MiniThreadPool pool(4);

    // 提交10个测试任务
    for (int i = 0; i < 10; ++i) {
        pool.submit([i]() {
            std::cout << "任务" << i << "执行，线程ID：" << std::this_thread::get_id() << std::endl;
            // 模拟任务耗时
            std::this_thread::sleep_for(std::chrono::milliseconds(100));
        });
    }

    // 等待所有任务执行一会儿
    std::this_thread::sleep_for(std::chrono::seconds(1));

    // 停止线程池
    pool.stop();

    // 尝试提交任务（此时线程池已停止，会被拒绝）
    pool.submit([]() {
        std::cout << "这个任务不会执行！" << std::endl;
    });

    return 0;
}