#ifndef EC__TOPIC_HPP
#define EC__TOPIC_HPP

#include <cstddef>
#include <cstdint>

namespace ec
{

// 话题（发布/订阅，每个话题只保留最新一份数据）。
// 思路借鉴跃鹿 basic_framework 的 modules/message_center：
//   发布者只管 publish()，订阅者只管 read()，两边互不 include；
// 区别：用模板让数据类型与订阅者上限在编译期确定 —— 没有字符串话题名、没有 malloc、没有链表。
//
// 语义（和 YueLu 的 QUEUE_SIZE=1 一致）：
//   每个订阅者各自记「读到第几条了」；read() 只在有新数据时返回 true；
//   连发多条只保留最新一条 —— 控制回路里读到的旧数据没有价值。
//
// 注意：publish()/read() 不是原子操作。生产者可能在中断里、消费者在主循环时，
//   不要在中断里对「会被主循环读的大结构体」直接 publish；中断里置标志，主循环 publish。
template <typename T, int MAX_SUBS = 4>
class Topic
{
public:
  static_assert(MAX_SUBS > 0, "Topic 至少要有 1 个订阅者槽位");

  Topic() : latest_(), seq_(0u)
  {
    for (int i = 0; i < MAX_SUBS; ++i) {
      seen_[i] = 0u;
      active_[i] = false;
    }
  }

  // 订阅：成功返回句柄 0..MAX_SUBS-1；槽位满返回 -1。
  // 订阅后第一次 read() 会拿到「当前最新一份」（若此前发布过）；之后只拿订阅后的新数据
  int subscribe()
  {
    for (int i = 0; i < MAX_SUBS; ++i) {
      if (!active_[i]) {
        active_[i] = true;
        seen_[i] = 0u;
        return i;
      }
    }
    return -1;
  }

  // 退订：句柄失效，槽位可被后来的 subscribe() 复用；对已退订的句柄返回 false
  bool unsubscribe(int sub)
  {
    if (!valid(sub)) {
      return false;
    }
    active_[sub] = false;
    return true;
  }

  // 发布：覆盖「最新一份」，所有订阅者随之变成「有新数据」。返回发布后的序号（从 1 起）
  uint32_t publish(const T & value)
  {
    latest_ = value;
    ++seq_;
    return seq_;
  }

  // 拉取：该订阅者有未读的新数据时，把最新一份拷到 out 并返回 true；
  // 否则返回 false 且不动 out
  bool read(int sub, T & out)
  {
    if (!valid(sub) || (seen_[sub] == seq_)) {
      return false;
    }
    out = latest_;
    seen_[sub] = seq_;
    return true;
  }

  // 只看不消费：把最新一份拷到 out；返回此前是否发布过
  bool peek(T & out) const
  {
    if (seq_ == 0u) {
      return false;
    }
    out = latest_;
    return true;
  }

  // 已发布次数，也相当于「最新一份」的版本号（订阅者靠它判断有没有新数据）
  uint32_t seq() const { return seq_; }

  // 当前有效订阅者个数
  int subscribers() const
  {
    int n = 0;
    for (int i = 0; i < MAX_SUBS; ++i) {
      if (active_[i]) {
        ++n;
      }
    }
    return n;
  }

private:
  bool valid(int sub) const
  {
    return (sub >= 0) && (sub < MAX_SUBS) && active_[sub];
  }

  T latest_;
  uint32_t seq_;
  uint32_t seen_[static_cast<std::size_t>(MAX_SUBS)];
  bool active_[static_cast<std::size_t>(MAX_SUBS)];
};

}  // namespace ec

#endif  // EC__TOPIC_HPP
