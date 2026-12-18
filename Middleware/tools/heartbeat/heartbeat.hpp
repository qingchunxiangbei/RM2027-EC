#ifndef EC__HEARTBEAT_HPP
#define EC__HEARTBEAT_HPP

#include <cstdint>

namespace ec
{

// 心跳守护（watchdog）：多个任务/链路各自定期 feed()，超过各自时限没喂就判定掉线，
// 由 poll() 对每个掉线对象触发一次回调（用来进安全状态：停电机、关激光、退出视觉接管）。
// 思路参考跃鹿 basic_framework 的 modules/daemon，但时间由调用方传入，不依赖 HAL，主机可测。
class Heartbeat
{
public:
  enum { MAX_WATCHERS = 8 };

  // 掉线回调：id 是 add() 返回的句柄，ctx 是 add() 时传入的用户指针。
  // 在 poll() 里被调用；回调里可以 feed()/remove()，不要 add()/poll()
  typedef void (*Callback)(int id, void * ctx);

  Heartbeat();

  // 注册一个被监视对象，从 now_ms 起计时：timeout_ms 内必须 feed() 一次。
  // timeout_ms == 0 或表满返回 -1；成功返回 0..MAX_WATCHERS-1
  int add(uint32_t timeout_ms, uint32_t now_ms, Callback on_timeout = nullptr, void * ctx = nullptr);

  // 喂一次：该对象在 now_ms 还有生命迹象。重新计时并解除已触发的掉线状态。
  // 句柄无效返回 false
  bool feed(int id, uint32_t now_ms);

  // 周期轮询（放 100 Hz 或 1 kHz 任务里）：对每个已超时且还没报过的对象触发一次回调。
  // 返回本次新触发的个数。对象重新 feed() 之前不会重复回调。
  int poll(uint32_t now_ms);

  // 该对象现在是否在时限内（未超时）。句柄无效返回 false
  bool alive(int id, uint32_t now_ms) const;

  // 该对象累计掉线次数（每次 poll 触发记 1，重新 feed 后计数保留）。句柄无效返回 0
  uint32_t timeouts(int id) const;

  // 已注册对象个数
  int count() const { return count_; }

  // 摘掉一个对象（句柄立刻失效）。成功返回 true
  bool remove(int id);

private:
  struct Watcher
  {
    uint32_t timeout_ms;
    uint32_t last_feed_ms;
    uint32_t timeouts;
    Callback on_timeout;
    void * ctx;
    bool active;
    bool fired;
  };

  bool valid(int id) const { return (id >= 0) && (id < MAX_WATCHERS) && w_[id].active; }

  Watcher w_[MAX_WATCHERS];
  int count_;
};

}  // namespace ec

#endif  // EC__HEARTBEAT_HPP
