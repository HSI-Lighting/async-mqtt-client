// HSI patch 4: a publish queued behind a QoS 1 PUBLISH goes out when its PUBACK arrives, without waiting for a
// TCP ack or the AsyncTCP poll (DMX Master 90108 bench 2026-11-27: replies 500 ms apart, 100-570 ms outliers).
#include <cassert>
#include <cstdio>

#include "AsyncMqttClient.hpp"

int main() {
  AsyncMqttClient mqtt;
  AsyncClient& tcp = *AsyncClient::instance;
  mqtt.setServer("broker", 1883).setClientId("puback-kick-test");
  mqtt.connect();
  tcp.completeConnect();
  tcp.receive({0x20, 2, 0, 0});
  assert(mqtt.connected());

  const uint16_t id = mqtt.publish("status", 1, true, "qos1");
  assert(id != 0);
  const size_t sentAfterQos1 = tcp.sent.size();
  assert(mqtt.publish("out", 0, false, "waits behind the qos1") == 1);
  assert(tcp.sent.size() == sentAfterQos1);  // held until the PUBACK

  tcp.receive({0x40, 2, static_cast<uint8_t>(id >> 8), static_cast<uint8_t>(id)});  // PUBACK, no poll after it
  assert(tcp.sent.size() == sentAfterQos1 + 1);
  assert(tcp.sent.back().at(0) == 0x30);
  std::puts("PUBACK kick test passed");
}
