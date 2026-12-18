#include "tools/heartbeat/heartbeat.hpp"

namespace ec
{

Heartbeat::Heartbeat() : w_(), count_(0)
{
  for (int i = 0; i < MAX_WATCHERS; ++i) {
    w_[i].timeout_ms = 0u;
    w_[i].last_feed_ms = 0u;
    w_[i].timeouts = 0u;
    w_[i].on_timeout = nullptr;
    w_[i].ctx = nullptr;
    w_[i].active = false;
    w_[i].fired = false;
  }
}

int Heartbeat::add(uint32_t timeout_ms, uint32_t now_ms, Callback on_timeout, void * ctx)
{
  if (timeout_ms == 0u) {
    return -1;
  }
  for (int i = 0; i < MAX_WATCHERS; ++i) {
    if (!w_[i].active) {
      w_[i].timeout_ms = timeout_ms;
      w_[i].last_feed_ms = now_ms;
      w_[i].timeouts = 0u;
      w_[i].on_timeout = on_timeout;
      w_[i].ctx = ctx;
      w_[i].active = true;
      w_[i].fired = false;
      ++count_;
      return i;
    }
  }
  return -1;
}

bool Heartbeat::feed(int id, uint32_t now_ms)
{
  if (!valid(id)) {
    return false;
  }
  w_[id].last_feed_ms = now_ms;
  w_[id].fired = false;
  return true;
}

int Heartbeat::poll(uint32_t now_ms)
{
  int fired_now = 0;
  for (int i = 0; i < MAX_WATCHERS; ++i) {
    Watcher & w = w_[i];
    if (!w.active || w.fired) {
      continue;
    }
    // 无符号减法：now_ms 跨过 32 位回绕时仍得到正确的时间差
    if ((uint32_t)(now_ms - w.last_feed_ms) <= w.timeout_ms) {
      continue;
    }
    w.fired = true;
    ++w.timeouts;
    ++fired_now;
    if (w.on_timeout != nullptr) {
      w.on_timeout(i, w.ctx);
    }
  }
  return fired_now;
}

bool Heartbeat::alive(int id, uint32_t now_ms) const
{
  if (!valid(id)) {
    return false;
  }
  return (uint32_t)(now_ms - w_[id].last_feed_ms) <= w_[id].timeout_ms;
}

uint32_t Heartbeat::timeouts(int id) const
{
  if (!valid(id)) {
    return 0u;
  }
  return w_[id].timeouts;
}

bool Heartbeat::remove(int id)
{
  if (!valid(id)) {
    return false;
  }
  w_[id].active = false;
  w_[id].fired = false;
  --count_;
  return true;
}

}  // namespace ec
