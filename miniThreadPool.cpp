#include "miniThreadPool.hpp"

void MiniThreadPool::start() {
    // 状态机约束，只有Init状态能启动
    if(pool_state_ != PoolState::Init) {
        std::cerr << "线程池非初始化状态，无法启动！当前状态：" << static_cast<int>(pool_state_.load()) << std::endl;
        return;
    }
    //创建指定数量的工作线程
    for(size_t i =0;i<thread_num_;++i) {
        workers_.emplace_back([this](){
            // 工作线程的核心循环（状态机驱动）
            while(true) {
                // 状态检查，Stopping/Stopped，直接退出
                if(pool_state_ == PoolState::Stopping || pool_state_ == PoolState::Stopped) {
                    break;
                }
                std::function<void()> task;
                {
                    // 加锁等待任务
                    std::unique_lock<std::mutex> lock(queue_mutex_);
                    // 条件变量： 任务队列为空 且线程池还在运行（Running状态），就等待
                    cv_.wait(lock, [this](){
                        return !task_queue_.empty() || pool_state_ != PoolState::Running;
                    });
                    // 再次检查状态：如果Stopping/Stopped，且任务队列为空，直接退出
                    if((pool_state_ == PoolState::Stopping || pool_state_ == PoolState::Stopped) && task_queue_.empty()) {
                        break;
                    }
                    // 取出任务
                    task = std::move(task_queue_.front());
                    task_queue_.pop();
                }
                // 执行任务（解锁后执行，防止锁持有时间过长）
                try {
                    task();
                } catch (const std::exception& e) {
                    std::cerr << "执行任务时发生异常：" << e.what() << std::endl;
                }
            }
            std::cout << "工作线程" << std::this_thread::get_id() << "退出" << std::endl;
        });
    }
    //将状态改为Running
    pool_state_ = PoolState::Running;
    std::cout << "线程池启动完成，线程数: " << thread_num_ << std::endl;
}

void MiniThreadPool::stop() {
    // 状态机约束，只处理Running和Init状态
    if(pool_state_ != PoolState::Running && pool_state_ != PoolState::Init) {
        std::cerr << "线程池非运行状态，无法停止！当前状态：" << static_cast<int>(pool_state_.load()) << std::endl;
        return;
    }
    // 将状态改为stopping状态(拒绝新任务)
    pool_state_ = PoolState::Stopping;
    std::cout << "线程池进入停止状态，拒绝接收新任务" << std::endl;
    // 唤醒所有等待的工作线程（强制退出循环）
    cv_.notify_all();
    // 等待所有工作线程退出
    for(auto& t :workers_) {
        if(t.joinable()) {
            t.join();
        }
    }
    // 将状态改为Stopped
    pool_state_ = PoolState::Stopped;
    std::cout << "-------------线程池已停止----------" << std::endl;
}