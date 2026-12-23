// 中间件主机侧检查：用 Tests/hal_mock 的 HAL 桩编译运行，不需要板子与 ARM 编译器
// 运行：sh tools/mw_check.sh

#include <cmath>
#include <cstdint>
#include <cstdio>
#include <cstring>

#include "io/buzzer/buzzer.hpp"
#include "io/laser/laser.hpp"
#include "io/servo/servo.hpp"
#include "io/vision/vision.hpp"
#include "motor/at8236/at8236.hpp"
#include "motor/encoder/encoder.hpp"
#include "tools/crc16/crc16.hpp"
#include "tools/heartbeat/heartbeat.hpp"
#include "tools/topic/topic.hpp"
#include "uart.h"

static int g_pass = 0;
static int g_fail = 0;

#define CHECK(cond)                                                      \
  do {                                                                   \
    if (cond) {                                                          \
      ++g_pass;                                                          \
    } else {                                                             \
      ++g_fail;                                                          \
      std::printf("FAIL %s:%d  %s\n", __FILE__, __LINE__, #cond);        \
    }                                                                    \
  } while (0)

static bool near_f(float a, float b, float eps = 1e-4f)
{
  return std::fabs(a - b) <= eps;
}

// 1. CRC16：标准向量 + 末尾小端校验
static void test_crc16()
{
  const char * s = "123456789";
  const uint16_t c = ec::crc16(reinterpret_cast<const uint8_t *>(s), 9u);
  CHECK(c == 0x29B1u);

  uint8_t frame[11];
  std::memcpy(frame, s, 9);
  frame[9] = (uint8_t)(c & 0xFFu);
  frame[10] = (uint8_t)(c >> 8);
  CHECK(ec::verify_crc16(frame, 11u));

  frame[3] ^= 0x01u;
  CHECK(!ec::verify_crc16(frame, 11u));
}

// 2. Servo：起振、预分频/周期、角度→CCR、越界夹紧、停振
static void test_servo()
{
  TIM_TypeDef tim = {};
  TIM_HandleTypeDef htim;
  htim.Instance = &tim;

  ec::Servo servo(&htim, TIM_CHANNEL_1, 72e6f, 180.0f);
  CHECK(tim.pwm_on_mask == 0u);

  servo.start();
  CHECK((tim.pwm_on_mask & 1u) != 0u);

  servo.set(90.0f);
  CHECK(tim.PSC == 71u);
  CHECK(tim.ARR == 19999u);
  CHECK(tim.CCR[0] == 1500u);

  servo.set(0.0f);
  CHECK(tim.CCR[0] == 500u);
  servo.set(180.0f);
  CHECK(tim.CCR[0] == 2500u);
  servo.set(360.0f);  // 超上限夹到 2500
  CHECK(tim.CCR[0] == 2500u);
  servo.set(-30.0f);  // 超下限夹到 500
  CHECK(tim.CCR[0] == 500u);

  servo.stop();
  CHECK((tim.pwm_on_mask & 1u) == 0u);
}

// 3. AT8236：占空比映射、方向脚、越界夹紧、reverse_dir
static void test_at8236()
{
  TIM_TypeDef tim = {};
  tim.ARR = 999u;  // 1000 个 tick 一个周期
  TIM_HandleTypeDef htim;
  htim.Instance = &tim;
  GPIO_TypeDef gpioc = {};

  ec::At8236 m1(&htim, TIM_CHANNEL_1, &gpioc, 0x0001u);
  m1.start();
  CHECK((tim.pwm_on_mask & 1u) != 0u);

  m1.set(0.5f, true);
  CHECK(tim.CCR[0] == 500u);
  CHECK((gpioc.ODR & 0x0001u) == 0u);  // 正转 → 方向脚低

  m1.set(0.5f, false);
  CHECK(tim.CCR[0] == 500u);
  CHECK((gpioc.ODR & 0x0001u) != 0u);  // 反转 → 方向脚高

  m1.set(2.0f, true);  // 超上限夹到 1.0
  CHECK(tim.CCR[0] == 1000u);
  m1.set(-1.0f, true);  // 超下限夹到 0
  CHECK(tim.CCR[0] == 0u);

  m1.stop();
  CHECK(tim.CCR[0] == 0u);

  // 反装电机：正转时方向脚翻转
  ec::At8236 m2(&htim, TIM_CHANNEL_2, &gpioc, 0x0002u, true);
  m2.set(0.25f, true);
  CHECK((gpioc.ODR & 0x0002u) != 0u);
  m2.set(0.25f, false);
  CHECK((gpioc.ODR & 0x0002u) == 0u);
}

// 4. Encoder：增量/累计/角速度、16 位回绕、dt<=0 归零
static void test_encoder()
{
  TIM_TypeDef tim = {};
  TIM_HandleTypeDef htim;
  htim.Instance = &tim;

  ec::Encoder enc(&htim, 40000.0f);  // 500 线 × 4 × 20
  enc.start();
  CHECK(tim.encoder_on == 1u);

  tim.CNT = 100u;
  const float w = enc.update(0.001f);
  // 100 计数 / 40000 × 2π / 0.001 s = 15.708 rad/s
  CHECK(near_f(w, 15.70796f, 0.01f));
  CHECK(enc.delta() == 100);
  CHECK(enc.total() == 100);
  CHECK(enc.radps() == w);

  // 跨越 16 位回绕：65500 → 36 实际是 +72（65500→65535→0→36）
  tim.CNT = 65500u;
  enc.update(0.001f);  // 从 100 到 65500：按有符号 16 位差值是 -136
  CHECK(enc.delta() == -136);
  tim.CNT = 36u;
  enc.update(0.001f);
  CHECK(enc.delta() == 72);

  // 静止 / 非法 dt
  enc.update(0.0f);
  CHECK(enc.radps() == 0.0f);

  enc.reset();
  CHECK(enc.total() == 0);
  CHECK(enc.delta() == 0);
  CHECK(tim.CNT == 0u);
}

// 5. Laser / Buzzer：电平开关、反相配置、上电默认关
static void test_gpio_io()
{
  GPIO_TypeDef gpioc = {};
  GPIO_TypeDef gpiob = {};

  ec::Laser laser(&gpioc, (uint16_t)(1u << 13));
  CHECK((gpioc.ODR & (1u << 13)) == 0u);  // 构造即关
  laser.on();
  CHECK((gpioc.ODR & (1u << 13)) != 0u);
  CHECK(laser.is_on());
  laser.off();
  CHECK((gpioc.ODR & (1u << 13)) == 0u);
  CHECK(!laser.is_on());

  ec::Buzzer bz(&gpiob, (uint16_t)(1u << 12));
  CHECK((gpiob.ODR & (1u << 12)) == 0u);
  bz.on();
  CHECK((gpiob.ODR & (1u << 12)) != 0u);
  bz.off();
  CHECK((gpiob.ODR & (1u << 12)) == 0u);

  // active_high=false：开 = 输出低
  ec::Laser inv(&gpioc, (uint16_t)(1u << 12), false);
  inv.on();
  CHECK((gpioc.ODR & (1u << 12)) == 0u);
  inv.off();
  CHECK((gpioc.ODR & (1u << 12)) != 0u);
}

// 6. VisionLink：逐字节收帧、CRC 错帧拒绝、掉线判断、发送帧结构与失败返回
static void test_vision()
{
  UART_HandleTypeDef huart;
  huart.id = 3;
  ec::VisionLink link(&huart);

  CHECK(!link.connected(200u));

  // 组一帧合法的 VisionToGimbal
  ec::VisionToGimbal tx;
  std::memset(&tx, 0, sizeof(tx));
  tx.head[0] = ec::VISION_HEAD_0;
  tx.head[1] = ec::VISION_HEAD_1;
  tx.mode = 2u;
  tx.fire = 1u;
  tx.yaw = 12.5f;
  tx.pitch = -3.25f;
  tx.distance = 1.75f;
  tx.crc16 = ec::crc16(reinterpret_cast<const uint8_t *>(&tx), 16u);

  const uint8_t * raw = reinterpret_cast<const uint8_t *>(&tx);
  mock_tick_set(1000u);
  bool got = false;
  for (uint32_t i = 0u; i < ec::VISION_FRAME_LEN; ++i) {
    const bool r = link.feed(raw[i]);
    if (i + 1u < ec::VISION_FRAME_LEN) {
      CHECK(!r);
    } else {
      got = r;
    }
  }
  CHECK(got);
  CHECK(link.mode() == 2u);
  CHECK(link.fire());
  CHECK(near_f(link.yaw(), 12.5f, 1e-6f));
  CHECK(near_f(link.pitch(), -3.25f, 1e-6f));
  CHECK(near_f(link.distance(), 1.75f, 1e-6f));
  CHECK(link.rx_frames() == 1u);
  CHECK(link.rx_errors() == 0u);
  CHECK(link.connected(200u));

  // 超时：1300 - 1000 = 300 > 200
  mock_tick_set(1300u);
  CHECK(!link.connected(200u));

  // 改一个数据字节 → CRC 失败，不计入合法帧
  uint8_t bad[ec::VISION_FRAME_LEN];
  std::memcpy(bad, raw, ec::VISION_FRAME_LEN);
  bad[5] ^= 0x01u;
  for (uint32_t i = 0u; i < ec::VISION_FRAME_LEN; ++i) {
    CHECK(!link.feed(bad[i]));
  }
  CHECK(link.rx_errors() == 1u);
  CHECK(link.rx_frames() == 1u);

  // 帧头前有杂字节 / 连续 0xA5：重新对齐后仍能收下
  CHECK(!link.feed(0x00u));
  CHECK(!link.feed(0xA5u));
  CHECK(!link.feed(0xA5u));
  CHECK(!link.feed(0x5Au));
  for (uint32_t i = 2u; i + 1u < ec::VISION_FRAME_LEN; ++i) {
    CHECK(!link.feed(raw[i]));
  }
  CHECK(link.feed(raw[ec::VISION_FRAME_LEN - 1u]));
  CHECK(link.rx_frames() == 2u);

  // 下行发送：18 字节、帧头、CRC、字段、失败返回 -1
  mock_uart_reset();
  mock_uart_force_fail(0);
  CHECK(link.send(2u, 0u, 45.0f, -5.5f, 180.0f) == 0);
  CHECK(mock_uart_last_len == 18u);
  CHECK(mock_uart_last_tx[0] == ec::VISION_HEAD_0);
  CHECK(mock_uart_last_tx[1] == ec::VISION_HEAD_1);
  CHECK(ec::verify_crc16(mock_uart_last_tx, ec::VISION_FRAME_LEN));

  ec::GimbalToVision out;
  std::memcpy(&out, mock_uart_last_tx, sizeof(out));
  CHECK(out.mode == 2u);
  CHECK(out.state == 0u);
  CHECK(near_f(out.yaw, 45.0f, 1e-6f));
  CHECK(near_f(out.pitch, -5.5f, 1e-6f));
  CHECK(near_f(out.chassis_yaw, 180.0f, 1e-6f));

  mock_uart_force_fail(1);
  CHECK(link.send(0u, 0u, 0.0f, 0.0f, 0.0f) == -1);
  mock_uart_force_fail(0);
}

// 7. Heartbeat：边界判活、掉线只报一次、重新喂恢复、回绕、表满与摘除
struct HbProbe
{
  int hits;
  int last_id;
};

static void on_hb_timeout(int id, void * ctx)
{
  HbProbe * p = static_cast<HbProbe *>(ctx);
  if (p != nullptr) {
    ++p->hits;
    p->last_id = id;
  }
}

static void test_heartbeat()
{
  ec::Heartbeat hb;
  CHECK(hb.count() == 0);

  // 非法参数与非法句柄
  CHECK(hb.add(0u, 1000u, nullptr, nullptr) == -1);
  CHECK(!hb.feed(-1, 1000u));
  CHECK(!hb.feed(0, 1000u));
  CHECK(!hb.feed(99, 1000u));
  CHECK(!hb.alive(0, 1000u));
  CHECK(hb.timeouts(0) == 0u);
  CHECK(!hb.remove(0));

  HbProbe p = {0, -1};
  const int hb_slow = hb.add(200u, 1000u, on_hb_timeout, &p);
  const int hb_fast = hb.add(50u, 1000u, on_hb_timeout, &p);
  CHECK(hb_slow == 0);
  CHECK(hb_fast == 1);
  CHECK(hb.count() == 2);

  // 刚好等于时限仍算活着，超 1 ms 才算掉线
  CHECK(hb.alive(hb_slow, 1200u));
  CHECK(!hb.alive(hb_slow, 1201u));
  CHECK(hb.alive(hb_fast, 1050u));
  CHECK(!hb.alive(hb_fast, 1051u));

  // poll：只有 fast 超时，回调一次；再 poll 不重复报
  CHECK(hb.poll(1200u) == 1);
  CHECK(p.hits == 1);
  CHECK(p.last_id == hb_fast);
  CHECK(hb.timeouts(hb_fast) == 1u);
  CHECK(hb.timeouts(hb_slow) == 0u);
  CHECK(hb.alive(hb_slow, 1200u));  // slow 仍活着
  CHECK(hb.poll(1200u) == 0);
  CHECK(p.hits == 1);

  // 重新喂：恢复存活，下一次超时还能再报
  CHECK(hb.feed(hb_fast, 1250u));
  CHECK(hb.feed(hb_slow, 1250u));  // slow 必须在 1300 前喂，否则它会在 1300 掉线
  CHECK(hb.alive(hb_fast, 1300u));  // 1300 恰好是 fast 的 50 ms 边界
  CHECK(hb.poll(1300u) == 0);
  CHECK(hb.poll(1350u) == 1);  // fast：1350 - 1250 = 100 > 50，再次掉线
  CHECK(p.hits == 2);
  CHECK(p.last_id == hb_fast);
  CHECK(hb.timeouts(hb_fast) == 2u);
  CHECK(hb.timeouts(hb_slow) == 0u);
  CHECK(hb.poll(1351u) == 0);

  // slow 在 1250 喂过，1450 是时限边界：1450 还活着，1451 掉线并回调
  CHECK(hb.alive(hb_slow, 1450u));
  CHECK(hb.poll(1450u) == 0);
  CHECK(hb.poll(1451u) == 1);
  CHECK(p.hits == 3);
  CHECK(p.last_id == hb_slow);
  CHECK(hb.timeouts(hb_slow) == 1u);

  // 多个对象同时超时 + 无回调也能正常工作
  ec::Heartbeat hb2;
  HbProbe p2 = {0, -1};
  const int a2 = hb2.add(100u, 0u, on_hb_timeout, &p2);
  const int b2 = hb2.add(100u, 0u, nullptr, nullptr);
  const int c2 = hb2.add(1000u, 0u, on_hb_timeout, &p2);
  CHECK(a2 == 0 && b2 == 1 && c2 == 2);
  CHECK(hb2.poll(101u) == 2);
  CHECK(p2.hits == 1);
  CHECK(hb2.timeouts(b2) == 1u);
  CHECK(hb2.poll(101u) == 0);

  // 32 位毫秒回绕：0xFFFFFFF0 喂过，0x000000B8 时刚好过了 0xC8 = 200 ms
  ec::Heartbeat hb3;
  HbProbe p3 = {0, -1};
  const int w3 = hb3.add(200u, 0xFFFFFF00u, on_hb_timeout, &p3);
  CHECK(w3 == 0);
  CHECK(!hb3.alive(w3, 0x0000007Fu));      // 383 ms > 200
  CHECK(hb3.poll(0x00000100u) == 1);       // 512 ms > 200
  CHECK(p3.hits == 1);
  CHECK(hb3.feed(w3, 0xFFFFFFF0u));
  CHECK(hb3.alive(w3, 0x000000B8u));       // 回绕后 200 ms，边界仍活
  CHECK(!hb3.alive(w3, 0x000000B9u));      // 201 ms
  CHECK(hb3.poll(0x000000B9u) == 1);
  CHECK(p3.hits == 2);
  CHECK(hb3.timeouts(w3) == 2u);

  // 表满 / 摘除 / 空位复用
  ec::Heartbeat hb4;
  for (int i = 0; i < ec::Heartbeat::MAX_WATCHERS; ++i) {
    CHECK(hb4.add(10u, 0u, nullptr, nullptr) == i);
  }
  CHECK(hb4.count() == ec::Heartbeat::MAX_WATCHERS);
  CHECK(hb4.add(10u, 0u, nullptr, nullptr) == -1);
  CHECK(hb4.remove(3));
  CHECK(!hb4.remove(3));
  CHECK(hb4.count() == ec::Heartbeat::MAX_WATCHERS - 1);
  CHECK(!hb4.feed(3, 1u));
  CHECK(!hb4.alive(3, 1u));
  CHECK(hb4.add(10u, 0u, nullptr, nullptr) == 3);
  CHECK(hb4.count() == ec::Heartbeat::MAX_WATCHERS);
  CHECK(hb4.feed(3, 1u));
}

// 8. Topic：发布/订阅、只留最新、各订阅者独立进度、退订复用、满表
struct TopicMsg
{
  uint8_t mode;
  float yaw;
  float dist;
};

static void test_topic()
{
  ec::Topic<TopicMsg, 2> t;
  CHECK(t.seq() == 0u);
  CHECK(t.subscribers() == 0);

  TopicMsg out;
  out.mode = 9u;
  out.yaw = 1.0f;
  out.dist = 2.0f;
  CHECK(!t.peek(out));
  CHECK(out.mode == 9u);  // 没有数据时 peek 不许改 out
  CHECK(!t.read(0, out));
  CHECK(!t.read(-1, out));
  CHECK(!t.unsubscribe(0));

  const int s0 = t.subscribe();
  const int s1 = t.subscribe();
  const int s2 = t.subscribe();
  CHECK(s0 == 0 && s1 == 1);
  CHECK(s2 == -1);  // 表满
  CHECK(t.subscribers() == 2);
  CHECK(!t.read(s0, out));  // 尚未发布

  TopicMsg m;
  m.mode = 1u;
  m.yaw = 10.5f;
  m.dist = 3.25f;
  CHECK(t.publish(m) == 1u);
  CHECK(t.seq() == 1u);

  // 连发两条只留最新一条
  m.mode = 2u;
  m.yaw = -5.0f;
  m.dist = 1.0f;
  CHECK(t.publish(m) == 2u);
  CHECK(t.peek(out));
  CHECK(out.mode == 2u);
  CHECK(near_f(out.yaw, -5.0f, 1e-6f));
  CHECK(near_f(out.dist, 1.0f, 1e-6f));

  // 每个订阅者各记各的进度；没新数据时 read 返回 false 且不动 out
  CHECK(t.read(s0, out));
  CHECK(out.mode == 2u);
  out.mode = 77u;
  CHECK(!t.read(s0, out));
  CHECK(out.mode == 77u);
  CHECK(t.read(s1, out));
  CHECK(out.mode == 2u);

  // 退订 → 槽位 0 复用；新订阅者能读到当前最新（第 3 条），读一次后就没了
  m.mode = 3u;
  m.yaw = 0.5f;
  m.dist = 0.25f;
  CHECK(t.publish(m) == 3u);
  CHECK(t.unsubscribe(s0));
  CHECK(!t.unsubscribe(s0));
  CHECK(t.subscribers() == 1);
  const int s3 = t.subscribe();
  CHECK(s3 == 0);
  CHECK(t.read(s3, out));
  CHECK(out.mode == 3u);
  CHECK(!t.read(s3, out));

  // s1 读过第 2 条，第 3 条还没读 → 能读到第 3 条
  CHECK(t.read(s1, out));
  CHECK(out.mode == 3u);

  // 默认模板参数 4 个槽：第 5 个返回 -1
  ec::Topic<int> t4;
  CHECK(t4.subscribe() == 0);
  CHECK(t4.subscribe() == 1);
  CHECK(t4.subscribe() == 2);
  CHECK(t4.subscribe() == 3);
  CHECK(t4.subscribe() == -1);
  CHECK(t4.subscribers() == 4);
}

int main()
{
  test_crc16();
  test_servo();
  test_at8236();
  test_encoder();
  test_gpio_io();
  test_vision();
  test_heartbeat();
  test_topic();

  std::printf("middleware checks: %d passed, %d failed\n", g_pass, g_fail);

  // 帧结构 18 字节由 vision.cpp 的 static_assert 在编译期保证，这里不重复计数

  if (g_fail == 0) {
    std::printf("ALL PASS\n");
    return 0;
  }
  return 1;
}
