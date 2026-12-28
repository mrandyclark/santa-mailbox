#pragma once

#include <string>
#include "esphome/core/component.h"
#include "freertos/FreeRTOS.h"
#include "freertos/queue.h"
#include "freertos/task.h"

namespace esphome::mailbox_reporter {

class MailboxReporter : public Component {
 public:
  void set_url(const std::string &url) { this->url_ = url; }
  void set_token(const std::string &token) { this->authorization_ = "Bearer " + token; }
  void setup() override;
  void loop() override;
  void dump_config() override;
  // Called only on ESPHome's main loop. Queuing never waits for the network.
  void report(bool test = false);

 protected:
  struct Event {
    char id[28];
    uint64_t uptime_ms;
    int rssi;
    bool test;
  };
  struct Result {
    char id[28];
    int status;
    int error;
    uint32_t elapsed_ms;
  };
  static void worker_entry_(void *arg);
  void worker_();
  QueueHandle_t events_{nullptr};
  QueueHandle_t results_{nullptr};
  TaskHandle_t worker_task_{nullptr};
  std::string url_;
  std::string authorization_;
  char boot_id_[17]{};
  uint32_t sequence_{0};
  uint32_t last_trigger_ms_{0};
  bool triggered_{false};
};

}  // namespace esphome::mailbox_reporter
