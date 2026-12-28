#include "mailbox_reporter.h"

#include <cstdio>
#include <cstring>
#include "esphome/core/log.h"
#include "esphome/core/hal.h"
#include "esphome/components/wifi/wifi_component.h"
#include "esp_crt_bundle.h"
#include "esp_http_client.h"
#include "esp_random.h"
#include "esp_timer.h"

namespace esphome::mailbox_reporter {
static const char *const TAG = "mailbox_post";

void MailboxReporter::setup() {
  snprintf(this->boot_id_, sizeof(this->boot_id_), "%08lx%08lx",
           static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()));
  this->events_ = xQueueCreate(4, sizeof(Event));
  this->results_ = xQueueCreate(4, sizeof(Result));
  if (this->events_ == nullptr || this->results_ == nullptr ||
      xTaskCreate(worker_entry_, "mailbox_post", 8192, this, 1, &this->worker_task_) != pdPASS) {
    if (this->events_ != nullptr) vQueueDelete(this->events_);
    if (this->results_ != nullptr) vQueueDelete(this->results_);
    this->events_ = nullptr;
    this->results_ = nullptr;
    this->mark_failed();
    ESP_LOGE(TAG, "Reporter unavailable; local mailbox operation continues");
  }
}

void MailboxReporter::dump_config() {
  ESP_LOGCONFIG(TAG, "Mailbox POST: background worker, queue=4, timeout=4000ms, no retries");
  // Never log URL credentials or the bearer token.
}

void MailboxReporter::report(bool test) {
  const uint32_t now = millis();
  // Count beam interruptions independently of the 12-second sound lockout.
  // A short cooldown suppresses chatter; these are not confirmed letter counts.
  if (!test && this->triggered_ && now - this->last_trigger_ms_ < 1000) return;
  if (!test) { this->triggered_ = true; this->last_trigger_ms_ = now; }
  if (this->events_ == nullptr || !wifi::global_wifi_component->is_connected()) {
    ESP_LOGW(TAG, "Event skipped: reporter or Wi-Fi unavailable; local operation continues");
    return;
  }
  Event event{};
  // Renew the boot ID before the sequence wraps (avoids reusing an event ID).
  if (++this->sequence_ == 0) {
    snprintf(this->boot_id_, sizeof(this->boot_id_), "%08lx%08lx",
             static_cast<unsigned long>(esp_random()), static_cast<unsigned long>(esp_random()));
    this->sequence_ = 1;
  }
  snprintf(event.id, sizeof(event.id), "%s-%lu", this->boot_id_, static_cast<unsigned long>(this->sequence_));
  event.uptime_ms = esp_timer_get_time() / 1000;
  event.rssi = wifi::global_wifi_component->wifi_rssi();
  event.test = test;
  if (xQueueSend(this->events_, &event, 0) != pdTRUE) {
    ESP_LOGW(TAG, "Event dropped: POST queue full; local operation continues");
    return;
  }
  ESP_LOGI(TAG, "Queued %s event %s", test ? "test" : "beam_broken", event.id);
}

void MailboxReporter::loop() {
  if (this->results_ == nullptr) return;
  Result result{};
  while (xQueueReceive(this->results_, &result, 0) == pdTRUE) {
    if (result.error == ESP_OK && result.status >= 200 && result.status < 300) {
      ESP_LOGI(TAG, "POST accepted: HTTP %d, event %s, %lu ms", result.status, result.id,
               static_cast<unsigned long>(result.elapsed_ms));
    } else {
      ESP_LOGW(TAG, "POST failed: HTTP %d, error %d, event %s, %lu ms; local operation continues",
               result.status, result.error, result.id, static_cast<unsigned long>(result.elapsed_ms));
    }
  }
}

void MailboxReporter::worker_entry_(void *arg) { static_cast<MailboxReporter *>(arg)->worker_(); }

void MailboxReporter::worker_() {
  Event event{};
  while (true) {
    if (xQueueReceive(this->events_, &event, portMAX_DELAY) != pdTRUE) continue;
    const int64_t start = esp_timer_get_time();
    Result result{};
    memcpy(result.id, event.id, sizeof(result.id));
    result.error = ESP_FAIL;
    // Drop stale queued events rather than delivering a backlog after an outage.
    if (static_cast<uint64_t>(start / 1000) - event.uptime_ms <= 30000) {
      char body[256];
      const int length = snprintf(body, sizeof(body),
          "{\"deviceId\":\"north-pole-mailbox\",\"eventId\":\"%s\",\"event\":\"%s\","
          "\"uptimeMs\":%llu,\"wifiRssi\":%d}",
          event.id, event.test ? "test" : "beam_broken",
          static_cast<unsigned long long>(event.uptime_ms), event.rssi);
      esp_http_client_config_t config{};
      config.url = this->url_.c_str();
      config.method = HTTP_METHOD_POST;
      config.timeout_ms = 4000;
      config.crt_bundle_attach = esp_crt_bundle_attach;
      config.disable_auto_redirect = true;  // Never forward the token to another URL.
      config.buffer_size = 1024;
      config.buffer_size_tx = 1024;
      auto client = esp_http_client_init(&config);
      if (client != nullptr) {
        esp_http_client_set_header(client, "Content-Type", "application/json");
        esp_http_client_set_header(client, "Authorization", this->authorization_.c_str());
        esp_http_client_set_post_field(client, body, length);
        result.error = esp_http_client_perform(client);
        result.status = esp_http_client_get_status_code(client);
        esp_http_client_cleanup(client);
      }
    }
    result.elapsed_ms = (esp_timer_get_time() - start) / 1000;
    // Only the main loop touches ESPHome automations/logging and Wi-Fi state.
    // A full result queue must never stall the reporter or local operation.
    xQueueSend(this->results_, &result, 0);
  }
}
}  // namespace esphome::mailbox_reporter
