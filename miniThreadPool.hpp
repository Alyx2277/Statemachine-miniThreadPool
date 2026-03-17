#include <queue>
#include <iostream>
#include <thread>
#include <mutex>
#include <atomic>
#include <condition_variable>
#include <vector>
#include <functional>


class MiniThreadPool
{
public:
    // 状态机状态枚举
    enum class PoolState {
      Init,
      Running,
      Stopping,
      Stopped
    };// 初始化中，运行中，停止中，已停止

    // 构造函数：初始化固定数量的工作线程
    explicit MiniThreadPool(size_t thread_num = 4)
        : pool_state_(PoolState::Init),thread_num_(thread_num){
        // 初始化工作线程
        start();
    };
    // 析构函数：停止线程池
    ~MiniThreadPool(){
        stop();
    };
    // 提交任务（带状态校验）
    template<typename F>
    bool submit(F&& task) {
        // 只有Running状态能提交任务
        if (pool_state_ != PoolState::Running){
            std::cerr<< "线程池非运行状态，无法提交任务！当前状态：" << static_cast<int>(pool_state_.load()) << std::endl;
            return false;
        }

        //任务入队
        std::lock_guard<std::mutex> lock(queue_mutex_);
        task_queue_.emplace(std::forward<F>(task));
        // 唤醒一个等待的工作线程
        cv_.notify_one();
        return true;
    };
    // 主动停止线程池
    void stop();
private:
    // 启动线程池（创建工作线程）
    void start();

    std::atomic<PoolState> pool_state_;                 // 状态机核心：线程池状态
    size_t thread_num_;                                 // 工作线程数量
    std::vector<std::thread> workers_;                  // 工作线程集合
    std::queue<std::function<void()>> task_queue_;      // 任务队列(存储无返回值的任意可调用对象)
    std::mutex queue_mutex_;                            // 任务队列的互斥锁
    std::condition_variable cv_;                        // 条件变量：用于线程等待/唤醒
};