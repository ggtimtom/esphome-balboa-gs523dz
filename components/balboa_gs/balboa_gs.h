#pragma once

#include <cmath>
#include <string>
#include "esphome/core/component.h"
#include "esphome/core/hal.h"
#include "esphome/core/log.h"
#include "esphome/components/sensor/sensor.h"
#include "esphome/components/text_sensor/text_sensor.h"
#include "esphome/components/binary_sensor/binary_sensor.h"
#include "esphome/components/switch/switch.h"
#include "esphome/components/button/button.h"
#include "esphome/components/climate/climate.h"
#include "esphome/components/select/select.h"

namespace esphome {
namespace balboa_gs {

static const uint8_t DISPLAY_DATA_BUFFER_SIZE = 74;
static const uint8_t DISPLAY_DATA_BITS = 71;
static const uint8_t TOTAL_DATA_BITS = 75;
static const uint32_t DURATION_NEW_CYCLE_US = 5000;
static const uint32_t BUTTON_PRESS_TIMER_MS = 500;
class BalboaGSComponent;

class BalboaSelect : public select::Select {
 public:
  void set_parent(BalboaGSComponent *parent) { this->parent_ = parent; }
  void control(const std::string &value) override;

 protected:
  BalboaGSComponent *parent_{nullptr};
};



class BalboaSwitch : public switch_::Switch {
 public:
  void set_parent(BalboaGSComponent *parent, uint8_t type) {
    this->parent_ = parent;
    this->type_ = type;
  }
  void write_state(bool state) override;

 protected:
  BalboaGSComponent *parent_{nullptr};
  uint8_t type_{0};
};

class BalboaButton : public button::Button {
 public:
  void set_parent(BalboaGSComponent *parent, uint8_t type) {
    this->parent_ = parent;
    this->type_ = type;
  }
  void press_action() override;

 protected:
  BalboaGSComponent *parent_{nullptr};
  uint8_t type_{0};
};

class BalboaClimate : public climate::Climate, public Component {
 public:
  void set_parent(BalboaGSComponent *parent) { this->parent_ = parent; }
  climate::ClimateTraits traits() override {
    auto traits = climate::ClimateTraits();
    traits.add_feature_flags(climate::CLIMATE_SUPPORTS_CURRENT_TEMPERATURE);
    traits.set_visual_min_temperature(15.0f);
    traits.set_visual_max_temperature(40.0f);
    traits.set_visual_temperature_step(0.5f);
    traits.set_supported_modes({climate::CLIMATE_MODE_OFF, climate::CLIMATE_MODE_HEAT});
    return traits;
  }
  void control(const climate::ClimateCall &call) override;

 protected:
  BalboaGSComponent *parent_{nullptr};
};

class BalboaGSComponent : public PollingComponent {
 public:
  void set_pins(InternalGPIOPin *clk, InternalGPIOPin *read, InternalGPIOPin *write) {
    this->clock_pin_ = clk;
    this->read_pin_ = read;
    this->write_pin_ = write;
    
  }
  void set_heating_mode_select(BalboaSelect *s) { this->heating_mode_select_ = s; }
  void set_heating_mode(const std::string &mode);
  void set_water_temp_sensor(sensor::Sensor *s) { this->water_temp_ = s; }
  void set_display_text_sensor(text_sensor::TextSensor *s) { this->display_text_ = s; }
  void set_raw_bits_sensor(text_sensor::TextSensor *s) { this->raw_bits_ = s; }
  void set_heating_mode_text_sensor(text_sensor::TextSensor *s) { this->heating_mode_text_ = s; }
  void set_filter_text_sensor(text_sensor::TextSensor *s) { this->filter_text_ = s; }
  void set_ampm_text_sensor(text_sensor::TextSensor *s) { this->ampm_text_ = s; }

  void set_heater_sensor(binary_sensor::BinarySensor *s) { this->heater_sensor_ = s; }
  void set_heat_icon_sensor(binary_sensor::BinarySensor *s) { this->heat_icon_sensor_ = s; }
  void set_filter_sensor(binary_sensor::BinarySensor *s) { this->filter_sensor_ = s; }
  void set_filter1_sensor(binary_sensor::BinarySensor *s) { this->filter1_sensor_ = s; }
  void set_filter2_sensor(binary_sensor::BinarySensor *s) { this->filter2_sensor_ = s; }
  void set_filtration_sensor(binary_sensor::BinarySensor *s) { this->filtration_sensor_ = s; }
  void set_display_backlight_sensor(binary_sensor::BinarySensor *s) { this->display_backlight_sensor_ = s; }
  void set_standard_mode_sensor(binary_sensor::BinarySensor *s) { this->standard_mode_sensor_ = s; }
  void set_eco_mode_sensor(binary_sensor::BinarySensor *s) { this->eco_mode_sensor_ = s; }
  void set_colon_sensor(binary_sensor::BinarySensor *s) { this->colon_sensor_ = s; }
  void set_am_sensor(binary_sensor::BinarySensor *s) { this->am_sensor_ = s; }
  void set_pm_sensor(binary_sensor::BinarySensor *s) { this->pm_sensor_ = s; }

  void set_pump1_switch(BalboaSwitch *s) { this->pump1_ = s; }
  void set_pump2_switch(BalboaSwitch *s) { this->pump2_ = s; }
  void set_blower_switch(BalboaSwitch *s) { this->blower_ = s; }
  void set_light_switch(BalboaSwitch *s) { this->light_ = s; }
  void set_climate(BalboaClimate *c) { this->climate_ = c; }

  void setup() override;
  void loop() override;
  void update() override;
  void dump_config() override;

  void set_target_temperature(float temp);
  void queue_command(uint8_t cmd_type);

 protected:
  static void IRAM_ATTR gpio_intr(BalboaGSComponent *arg);
  void decode_display_data();
  char lookup_lcd_character(uint8_t segment_bits);
  BalboaSelect *heating_mode_select_{nullptr};

  InternalGPIOPin *clock_pin_{nullptr};
  InternalGPIOPin *read_pin_{nullptr};
  InternalGPIOPin *write_pin_{nullptr};

  ISRInternalGPIOPin clock_isr_;
  ISRInternalGPIOPin read_isr_;
  ISRInternalGPIOPin write_isr_;

  volatile uint8_t display_data_buffer_[DISPLAY_DATA_BUFFER_SIZE]{0};
  volatile uint32_t clock_interrupt_time_{0};
  volatile int clock_bit_counter_{0};
  volatile uint8_t data_index_{0};
  volatile bool display_data_buffer_ready_{false};
  volatile bool display_data_buffer_overflow_{false};

  volatile bool write_display_data_{false};
  volatile bool write_mode_{false};
  volatile bool write_temp_up_{false};
  volatile bool write_temp_down_{false};
  volatile bool write_light_{false};
  volatile bool write_pump1_{false};
  volatile bool write_pump2_{false};
  volatile bool write_blower_{false};
  volatile bool write_time_{false};
  volatile uint8_t tx_hold_cycles_{0};

  float water_temperature_{NAN};
  float set_temperature_{NAN};
  char lcd_display_[6]{"----"};
  char raw_status_bits_[44]{""};

  bool display_button_{false};
  bool display_colon_{false};
  bool display_backlight_{false};
  bool display_filter1_{false};
  bool display_filter2_{false};
  bool display_heat_icon_{false};
  bool display_filter_{false};
  bool display_filtration_{false};
  bool display_heater_{false};
  bool display_pump1_{false};
  bool display_pump2_{false};
  bool display_blower_{false};
  bool display_light_{false};
  bool display_standard_mode_{false};
  bool display_eco_mode_{false};
  bool display_pm_{false};
  bool display_am_{false};
  bool initial_set_temp_queried_{false};

  int update_heating_mode_{0};
  uint32_t heating_mode_timer_prev_ms_{0};

  int update_temp_direction_{0};
  int update_temp_button_presses_{0};
  uint32_t button_press_timer_prev_ms_{0};

  sensor::Sensor *water_temp_{nullptr};
  text_sensor::TextSensor *display_text_{nullptr};
  text_sensor::TextSensor *raw_bits_{nullptr};
  text_sensor::TextSensor *heating_mode_text_{nullptr};
  text_sensor::TextSensor *filter_text_{nullptr};
  text_sensor::TextSensor *ampm_text_{nullptr};

  binary_sensor::BinarySensor *heater_sensor_{nullptr};
  binary_sensor::BinarySensor *heat_icon_sensor_{nullptr};
  binary_sensor::BinarySensor *filter_sensor_{nullptr};
  binary_sensor::BinarySensor *filter1_sensor_{nullptr};
  binary_sensor::BinarySensor *filter2_sensor_{nullptr};
  binary_sensor::BinarySensor *filtration_sensor_{nullptr};
  binary_sensor::BinarySensor *display_backlight_sensor_{nullptr};
  binary_sensor::BinarySensor *standard_mode_sensor_{nullptr};
  binary_sensor::BinarySensor *eco_mode_sensor_{nullptr};
  binary_sensor::BinarySensor *colon_sensor_{nullptr};
  binary_sensor::BinarySensor *am_sensor_{nullptr};
  binary_sensor::BinarySensor *pm_sensor_{nullptr};

  BalboaSwitch *pump1_{nullptr}, *pump2_{nullptr}, *blower_{nullptr}, *light_{nullptr};
  BalboaClimate *climate_{nullptr};
};

}  // namespace balboa_gs
}  // namespace esphome
