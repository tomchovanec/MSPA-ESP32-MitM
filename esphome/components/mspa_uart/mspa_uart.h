#pragma once
#include <cmath>
#include <cstring>
#include <optional>
#include <string>
#include <vector>
#include "esphome.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/number/number.h"
#include "esphome/components/select/select.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/uart/uart.h"

namespace esphome {
namespace mspa {

static const char *TAG = "mspa_uart";

class MSPAUartComponent : public esphome::Component {
public:
  MSPAUartComponent(uart::UARTComponent *uart_spa,
                    uart::UARTComponent *uart_kbd)
      : uart_spa_(uart_spa), uart_kbd_(uart_kbd) {}

  void setup() override {
    ESP_LOGI(TAG, "MSpa F-TR062W UART bridge initialized");
    kbd_idx_ = 0;
    spa_idx_ = 0;
    memset(kbd_buf_, 0, 10);
    memset(spa_buf_, 0, 10);
    last_watchdog_ = millis();
    controller_telemetry_.start(last_watchdog_);
    last_on_f_ = last_on_h_ = last_on_u_ = last_on_b_ = 0;
    real_f_ = real_h_ = real_u_ = false;
    blink_start_f_ = 0;
    is_blinking_f_ = false;
  }

  // Entity bindings
  void set_temp_sensor(sensor::Sensor *s) { temp_sensor_ = s; }
  void set_setpoint_sensor(number::Number *s) { setpoint_sensor_ = s; }
  void set_f_switch(switch_::Switch *s) { f_switch_ = s; }
  void set_h_switch(switch_::Switch *s) { h_switch_ = s; }
  void set_u_switch(switch_::Switch *s) { u_switch_ = s; }
  void set_b_select(select::Select *s) { b_select_ = s; }
  void set_filter_alert_sensor(binary_sensor::BinarySensor *s) {
    filter_alert_sensor_ = s;
  }

  void set_water_circuit_status_sensor(sensor::Sensor *s) {
    water_circuit_status_sensor_ = s;
  }
  void set_filtration_requested_sensor(binary_sensor::BinarySensor *s) {
    filtration_requested_sensor_ = s;
  }
  void set_flow_fault_sensor(binary_sensor::BinarySensor *s) {
    flow_fault_sensor_ = s;
  }
  void set_temperature_fault_sensor(binary_sensor::BinarySensor *s) {
    temperature_fault_sensor_ = s;
  }

  std::string controller_uart_status() {
    const uint32_t now = millis();
    const char *status = controller_telemetry_.status(now);
    if (panel_test_active_)
      return std::string(panel_test_telemetry_.status(now)) + " (test)";
    return status;
  }

  void replay_flow_sample(bool request_filter, int32_t circuit_status) {
    if (!flow_fault_sensor_ || (circuit_status != 0 && circuit_status != 3))
      return;
    if (controller_has_traffic()) {
      stop_flow_replay();
      ESP_LOGW(TAG, "F1 replay rejected: controller UART has traffic");
      return;
    }

    if (!replay_flow_) {
      replay_flow_.emplace();
      set_timeout("flow_replay", DIAGNOSTIC_TIMEOUT_MS, [this]() { stop_flow_replay(); });
    }
    replay_flow_->set_request(request_filter);
    const auto status = static_cast<uint8_t>(circuit_status);
    const uint8_t frame[]{0xA5, 0x08, status, static_cast<uint8_t>(0xAD + status)};
    uint8_t buffer[10]{};
    uint8_t index = 0;
    for (uint8_t byte : frame)
      process_machine(byte, buffer, index, true, &*replay_flow_);
    ESP_LOGD(TAG, "F1 replay: filtration=%s A5:08:%02X:%02X",
             request_filter ? "on" : "off", status, frame[3]);
  }

  void stop_flow_replay() {
    if (!replay_flow_)
      return;
    cancel_timeout("flow_replay");
    replay_flow_.reset();
    publish_flow_state(flow_);
    ESP_LOGI(TAG, "F1 replay ended; controller diagnostics restored");
  }

  void write_panel_test_frame(const std::vector<int32_t> &frame) {
    if (frame.size() < 4 || frame.size() > 5 || frame[0] != 0xA5 ||
        frame.size() != (frame[1] == 0x1B ? 5u : 4u)) {
      ESP_LOGW(TAG, "Panel test rejected: invalid frame header or length");
      return;
    }
    uint8_t bytes[5];
    uint8_t checksum = 0;
    for (size_t i = 0; i < frame.size(); ++i) {
      if (frame[i] < 0 || frame[i] > 255) {
        ESP_LOGW(TAG, "Panel test rejected: byte outside 0..255");
        return;
      }
      bytes[i] = static_cast<uint8_t>(frame[i]);
      if (i + 1 < frame.size())
        checksum += bytes[i];
    }
    if (checksum != bytes[frame.size() - 1]) {
      ESP_LOGW(TAG, "Panel test rejected: invalid frame checksum");
      return;
    }
    if (controller_has_traffic()) {
      stop_panel_test();
      ESP_LOGW(TAG, "Panel test rejected: controller UART has traffic");
      return;
    }

    // Send only to the panel and ignore its requests while this test is active.
    if (!panel_test_active_) {
      panel_test_active_ = true;
      panel_test_telemetry_.start(millis());
      kbd_idx_ = 0;
      retry_f_ = retry_h_ = retry_u_ = retry_b_ = 0;
      set_timeout("panel_test", DIAGNOSTIC_TIMEOUT_MS, [this]() { stop_panel_test(); });
    }
    uart_kbd_->write_array(bytes, frame.size());
    panel_test_telemetry_.record(bytes[1], millis());
    if (bytes[1] == 0x06)
      update_temperature_fault(bytes[2], true);
    char hex[sizeof(bytes) * 3];
    format_hex_pretty_to(hex, bytes, frame.size());
    ESP_LOGD(TAG, "Panel test TX: %s", hex);
  }

  void stop_panel_test() {
    if (!panel_test_active_)
      return;
    cancel_timeout("panel_test");
    panel_test_active_ = false;
    publish_temperature_fault(temperature_fault_);
    ESP_LOGI(TAG, "Panel test ended; normal UART forwarding restored");
  }

  // F-TR062W captures confirm panel requests 0x02 for filtration and
  // 0x03 for bubbles. See docs/STAV.md for frame directions and evidence.
  // Home Assistant commands
  void control_filtration(bool active) {
    if (panel_test_active_)
      return;
    target_f_ = active;
    retry_f_ = 3;
    inject_cmd(0x02, active ? 0x01 : 0x00);
  }
  void control_heating(bool active) {
    if (panel_test_active_)
      return;
    target_h_ = active;
    retry_h_ = 3;
    inject_cmd(0x01, active ? 0x01 : 0x00);
  }
  void control_uvc(bool active) {
    if (panel_test_active_)
      return;
    target_u_ = active;
    retry_u_ = 3;
    inject_cmd(UVC_COMMAND, active ? 0x01 : 0x00);
  }
  void control_bubbles(uint8_t level) {
    if (panel_test_active_ || level > 3)
      return;
    target_b_ = level;
    retry_b_ = 3;
    inject_cmd(0x03, level);
    publish_bubble_level(level);
  }
  void control_setpoint(float temperature) {
    if (panel_test_active_ || !valid_setpoint(temperature))
      return;
    const auto value = static_cast<uint8_t>(std::lround(temperature * 2.0f));
    inject_cmd(0x04, value);
    publish_setpoint(value / 2.0f);
  }
  void set_lock(bool mode) { lock_ = mode; }
  void inject_cmd(uint8_t id, uint8_t val) {
    uint8_t b[4] = {0xA5, id, val, (uint8_t)(0xA5 + id + val)};
    uart_spa_->write_array(b, 4);
    if (id == 0x02)
      publish_filtration_request(val);
    ESP_LOGI(TAG, "UI Pulse Sent: ID=0x%02X VAL=0x%02X", id, val);
  }

  void loop() override {
    while (uart_kbd_->available()) {
      uint8_t c;
      if (uart_kbd_->read_byte(&c) && !panel_test_active_) {
        process_machine(c, kbd_buf_, kbd_idx_, false);
      }
    }
    while (uart_spa_->available()) {
      uint8_t c;
      if (uart_spa_->read_byte(&c)) {
        last_controller_rx_ = millis();
        if (replay_flow_)
          stop_flow_replay();
        if (panel_test_active_)
          stop_panel_test();
        // Preserve every controller byte on the wire. Decode it for HA separately.
        uart_kbd_->write_byte(c);
        process_machine(c, spa_buf_, spa_idx_, true);
      }
    }

    uint32_t now = millis();
    // Filter feedback combines the 0x1A indicator with the 0x08 pump status.
    bool f_active =
        (last_on_f_ > 0 && (now - last_on_f_ < 1500)) && physical_f_on_;
    if (f_active != real_f_) {
      real_f_ = f_active;
      target_f_ = real_f_;
      retry_f_ = 0;
      if (f_switch_)
        f_switch_->publish_state(real_f_);
    }
    update_silk(now, last_on_h_, real_h_, target_h_, retry_h_, h_switch_);
    update_silk(now, last_on_u_, real_u_, target_u_, retry_u_, u_switch_);

    // A blinking indicator with the pump off reports a filter alert.
    if (filter_alert_sensor_) {
      bool alert = (is_blinking_f_ && !physical_f_on_);
      if (alert != last_alert_val_) {
        last_alert_val_ = alert;
        filter_alert_sensor_->publish_state(alert);
      }
    }

    if (!panel_test_active_ && now - last_watchdog_ > 2500) {
      last_watchdog_ = now;
      run_watchdog();
    }
  }

protected:
  // UV-C request captured on the F-TR062W panel.
  static constexpr uint8_t UVC_COMMAND = 0x15;
  static constexpr uint32_t FLOW_START_TIMEOUT_MS = 5000;
  static constexpr uint32_t FLOW_STATUS_MAX_GAP_MS = 2500;
  static constexpr uint32_t DIAGNOSTIC_QUIET_MS = 3000;
  static constexpr uint32_t DIAGNOSTIC_TIMEOUT_MS = 120000;
  static constexpr uint32_t CONTROLLER_TELEMETRY_TIMEOUT_MS = 5000;
  static constexpr uint8_t MAX_WATER_TEMPERATURE_RAW = 50 * 2;

  struct ControllerTelemetry {
    std::optional<uint32_t> startup;
    std::optional<uint32_t> last_frame;
    std::optional<uint32_t> last_temperature;

    void start(uint32_t now) {
      startup = now;
      last_frame.reset();
      last_temperature.reset();
    }

    void record(uint8_t command, uint32_t now) {
      last_frame = now;
      if (command == 0x06) {
        last_temperature = now;
        startup.reset();
      }
    }

    const char *status(uint32_t now) {
      expire(startup, now);
      expire(last_frame, now);
      expire(last_temperature, now);
      if (last_temperature.has_value())
        return "Receiving temperature";
      if (startup.has_value())
        return "Waiting for temperature";
      if (last_frame.has_value())
        return "Temperature frames missing";
      return "No valid controller frames";
    }

    static void expire(std::optional<uint32_t> &timestamp, uint32_t now) {
      if (timestamp.has_value() && now - *timestamp >= CONTROLLER_TELEMETRY_TIMEOUT_MS)
        timestamp.reset();
    }
  };

  struct FlowState {
    bool requested{false};
    bool confirmed{false};
    bool fault{false};
    bool has_status{false};
    uint32_t last_status{0};
    std::optional<uint32_t> zero_since;

    void set_request(bool active) {
      if (active == requested)
        return;
      requested = active;
      confirmed = false;
      zero_since.reset();
    }
  };

  uart::UARTComponent *uart_spa_;
  uart::UARTComponent *uart_kbd_;

  sensor::Sensor *temp_sensor_{nullptr};
  number::Number *setpoint_sensor_{nullptr};
  switch_::Switch *f_switch_{nullptr}, *h_switch_{nullptr}, *u_switch_{nullptr};
  select::Select *b_select_{nullptr};
  binary_sensor::BinarySensor *filter_alert_sensor_{nullptr};
  sensor::Sensor *water_circuit_status_sensor_{nullptr};
  binary_sensor::BinarySensor *filtration_requested_sensor_{nullptr};
  binary_sensor::BinarySensor *flow_fault_sensor_{nullptr};
  binary_sensor::BinarySensor *temperature_fault_sensor_{nullptr};
  std::optional<bool> temperature_fault_;

  FlowState flow_;
  std::optional<FlowState> replay_flow_;
  ControllerTelemetry controller_telemetry_;
  ControllerTelemetry panel_test_telemetry_;
  uint32_t last_controller_rx_{0};
  bool panel_test_active_{false};

  bool real_f_{false}, real_h_{false}, real_u_{false}, physical_f_on_{false};
  bool lock_{false};

  bool target_f_{false}, target_h_{false}, target_u_{false};
  uint8_t target_b_{0};
  uint8_t retry_f_{0}, retry_h_{0}, retry_u_{0}, retry_b_{0};

  uint32_t last_watchdog_{0};
  uint32_t last_on_f_{0}, last_on_h_{0}, last_on_u_{0}, last_on_b_{0};

  // Filter alert state
  uint32_t last_handle_1A_{0};
  uint32_t blink_start_f_{0};
  bool is_blinking_f_{false};
  bool last_f_on_{false};
  bool last_alert_val_{false};

  uint8_t kbd_buf_[10], kbd_idx_{0};
  uint8_t spa_buf_[10], spa_idx_{0};

  bool controller_has_traffic() {
    // This guard cannot establish that the controller is physically unplugged.
    return uart_spa_->available() || millis() - last_controller_rx_ < DIAGNOSTIC_QUIET_MS;
  }

  void process_machine(uint8_t c, uint8_t *buf, uint8_t &idx, bool from_spa,
                       FlowState *replay = nullptr) {
    if (idx == 0 && c != 0xA5 && c != 0x00)
      return;
    buf[idx++] = c;
    while (idx >= 2) {
      const bool a5_frame = buf[0] == 0xA5;
      const uint8_t len = a5_frame && buf[1] != 0x1B ? 4 : 5;
      if (idx < len)
        return;

      // A5 can appear in a payload or checksum. Check the complete frame first.
      auto checksum = a5_frame ? buf[0] : static_cast<uint8_t>(-0x11);
      for (uint8_t i = 1; i < len - 1; ++i)
        checksum += buf[i];
      if (checksum == buf[len - 1]) {
        handle_valid_frame(buf, len, a5_frame, from_spa, replay);
        idx = 0;
        return;
      }

      // Recover an A5 start that followed a truncated or corrupt frame.
      uint8_t next = 1;
      while (next < idx && buf[next] != 0xA5)
        ++next;
      idx -= next;
      std::memmove(buf, buf + next, idx);
    }
  }

  void handle_valid_frame(const uint8_t *buf, uint8_t len, bool a5_frame, bool from_spa,
                          FlowState *replay) {
    if (!a5_frame) {
      if (!from_spa && !lock_)
        uart_spa_->write_array(buf, len);
    } else if (from_spa) {
      if (!replay)
        handle_controller_frame(buf[1], buf[2], len == 5 ? buf[3] : 0);
      else if (buf[1] == 0x08)
        update_flow_fault(*replay, buf[2], millis(), true);
    } else if (!lock_ || buf[1] == 0x0D) {
      uart_spa_->write_array(buf, len);
      handle_panel_request(buf[1], buf[2]);
    }
  }

  void handle_panel_request(uint8_t id, uint8_t value) {
    // Forwarded panel requests supersede pending HA retries for the same function.
    if (id == 0x03 && value <= 3) {
      retry_b_ = 0;
      publish_bubble_level(value);
    } else if (id == 0x04) {
      publish_setpoint(value / 2.0f);
    } else if (id == 0x01 && value <= 1) {
      retry_h_ = 0;
    } else if (id == 0x02 && value <= 1) {
      retry_f_ = 0;
      publish_filtration_request(value);
    } else if (id == UVC_COMMAND && value <= 1) {
      retry_u_ = 0;
    }
  }

  void publish_filtration_request(uint8_t value) {
    // This is the last explicit request sent on the wire, not pump feedback.
    if (value > 1)
      return;
    const bool requested = value == 1;
    flow_.set_request(requested);
    if (filtration_requested_sensor_ &&
        (!filtration_requested_sensor_->has_state() ||
         filtration_requested_sensor_->state != requested))
      filtration_requested_sensor_->publish_state(requested);
  }

  void publish_flow_state(const FlowState &flow) {
    if (!flow_fault_sensor_)
      return;
    if (!flow.has_status) {
      if (flow_fault_sensor_->has_state())
        flow_fault_sensor_->invalidate_state();
    } else if (!flow_fault_sensor_->has_state() || flow_fault_sensor_->state != flow.fault) {
      flow_fault_sensor_->publish_state(flow.fault);
    }
  }

  void publish_temperature_fault(std::optional<bool> fault) {
    if (!temperature_fault_sensor_)
      return;
    if (!fault.has_value()) {
      if (temperature_fault_sensor_->has_state())
        temperature_fault_sensor_->invalidate_state();
    } else if (!temperature_fault_sensor_->has_state() ||
               temperature_fault_sensor_->state != *fault) {
      temperature_fault_sensor_->publish_state(*fault);
    }
  }

  void update_temperature_fault(uint8_t raw, bool panel_test = false) {
    // The F-TR062W panel showed 50.0 C for 0x64 and F0 for 0x65.
    const bool fault = raw > MAX_WATER_TEMPERATURE_RAW;
    if (!panel_test)
      temperature_fault_ = fault;
    publish_temperature_fault(fault);
  }

  void update_flow_fault(FlowState &flow, uint8_t status, uint32_t now,
                         bool replay = false) {
    if (!flow_fault_sensor_)
      return;

    // Infer F1 for a failed filtration start. No standalone error frame is known.
    // On the isolated panel, repeated 0x00 caused F1 and 0x03 prevented it.
    const bool previous_fault = flow.fault;
    const bool gap = now - flow.last_status > FLOW_STATUS_MAX_GAP_MS;
    flow.last_status = now;
    flow.has_status = true;
    if (status == 0x03) {
      flow.confirmed = true;
      flow.zero_since.reset();
      flow.fault = false;
    } else if (!flow.requested || flow.confirmed || status != 0x00) {
      flow.zero_since.reset();
    } else {
      if (gap || !flow.zero_since)
        flow.zero_since = now;
      if (now - *flow.zero_since >= FLOW_START_TIMEOUT_MS)
        flow.fault = true;
    }

    if (replay || !replay_flow_)
      publish_flow_state(flow);
    if (!previous_fault && flow.fault)
      ESP_LOGW(TAG, "F1 inferred: %swater circuit did not confirm filtration startup",
               replay ? "[API replay] " : "");
  }

  void publish_bubble_level(uint8_t level) {
    // The YAML select has options in wire-protocol order.
    if (b_select_ && b_select_->active_index() != static_cast<size_t>(level))
      b_select_->publish_state(static_cast<size_t>(level));
  }

  bool valid_setpoint(float temperature) const {
    return setpoint_sensor_ && temperature >= setpoint_sensor_->traits.get_min_value() &&
           temperature <= setpoint_sensor_->traits.get_max_value();
  }

  void publish_setpoint(float temperature) {
    if (valid_setpoint(temperature) &&
        (!setpoint_sensor_->has_state() || setpoint_sensor_->state != temperature))
      setpoint_sensor_->publish_state(temperature);
  }

  void handle_controller_frame(uint8_t id, uint8_t d1, uint8_t d2) {
    uint32_t now = millis();
    controller_telemetry_.record(id, now);
    if (id == 0x1A) {
      bool f_on = (d1 & 0x01);
      if (f_on) {
        if (!last_f_on_) { // Rising edge
          uint32_t dt = now - last_on_f_;
          if (dt > 400 && dt < 1500) {
            if (!is_blinking_f_) {
              is_blinking_f_ = true;
              blink_start_f_ = now;
            }
          } else {
            is_blinking_f_ = false;
            blink_start_f_ = 0;
          }
        }
        last_on_f_ = now;
      } else {
        if (now - last_on_f_ > 1500) {
          is_blinking_f_ = false;
          blink_start_f_ = 0;
        }
      }
      last_f_on_ = f_on;
      if (d1 & 0x02)
        last_on_h_ = now;
      if (d1 & 0x04)
        last_on_u_ = now;
      last_handle_1A_ = now;
    } else if (id == 0x08) {
      physical_f_on_ = (d1 & 0x01);
      update_flow_fault(flow_, d1, now);
      // 0x00 is also reported at idle; retain the raw byte for diagnosis.
      if (water_circuit_status_sensor_ &&
          (!water_circuit_status_sensor_->has_state() ||
           water_circuit_status_sensor_->state != d1))
        water_circuit_status_sensor_->publish_state(d1);
    } else if (id == 0x1B) {
      // Legacy feedback can confirm the requested level or report the actual one.
      if (d1 <= 3 && (retry_b_ == 0 || d1 == target_b_)) {
        retry_b_ = 0;
        publish_bubble_level(d1);
      }
      publish_setpoint(static_cast<int8_t>(d2) + 30.0f);
    } else if (id == 0x06) {
      if (temp_sensor_)
        temp_sensor_->publish_state(d1 / 2.0f);
      update_temperature_fault(d1);
    }
  }

  void update_silk(uint32_t now, uint32_t last_on, bool &real, bool &target,
                   uint8_t &retry, switch_::Switch *sw) {
    bool active = (last_on > 0 && (now - last_on < 1500));
    if (active != real) {
      real = active;
      target = real;
      retry = 0;
      if (sw)
        sw->publish_state(real);
    }
  }

  void run_watchdog() {
    // Retry HA requests that still lack controller feedback.
    check_target(target_f_, real_f_, retry_f_, 0x02, f_switch_);
    check_target(target_h_, real_h_, retry_h_, 0x01, h_switch_);
    check_target(target_u_, real_u_, retry_u_, UVC_COMMAND, u_switch_);
    if (retry_b_ > 0) {
      retry_b_--;
      inject_cmd(0x03, target_b_);
    }
  }

  void check_target(bool target, bool real, uint8_t &retry, uint8_t cmd_id,
                    switch_::Switch *sw) {
    if (target != real && retry > 0) {
      retry--;
      inject_cmd(cmd_id, target ? 0x01 : 0x00);
      ESP_LOGW(TAG, "Sniper 0x%02X Retry (%d left)", cmd_id, retry);
    } else if (retry == 0) {
      if (target != real && sw)
        sw->publish_state(real);
      target = real;
    }
  }


};

} // namespace mspa
} // namespace esphome
