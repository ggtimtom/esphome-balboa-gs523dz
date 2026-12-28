#pragma once
#include "esphome.h"
#include "Balboa_GS_Interface.h"

namespace esphome {
namespace balboa_gs {

class BalboaGSComponent;

class BalboaSwitch : public switch_::Switch {
 public:
  void set_parent(BalboaGSComponent *parent, int type) { parent_ = parent; type_ = type; }
  void write_state(bool state) override;
 protected:
  BalboaGSComponent *parent_{nullptr};
  int type_{0};
};

class BalboaButton : public button::Button {
 public:
  void set_parent(BalboaGSComponent *parent) { parent_ = parent; }
  void press_action() override;
 protected:
  BalboaGSComponent *parent_{nullptr};
};

class BalboaClimate : public climate::Climate, public Component {
 public:
  void set_parent(BalboaGSComponent *parent) { parent_ = parent; }
  climate::ClimateTraits traits() override {
    auto traits = climate::ClimateTraits();
    traits.set_supports_current_temperature(true);
    traits.set_visual_min_temperature(15.0f);
    traits.set_visual_max_temperature(40.0f);
    traits.set_visual_temperature_step(0.5f);
    traits.set_supported_modes({climate::CLIMATE_MODE_HEAT});
    return traits;
  }
  void control(const climate::ClimateCall &call) override;
 protected:
  BalboaGSComponent *parent_{nullptr};
};

class BalboaGSComponent : public PollingComponent {
 public:
  BalboaInterface balboa;

  BalboaGSComponent(uint8_t clk, uint8_t read, uint8_t write) : balboa(clk, read, write) {}

  void set_water_temp_sensor(sensor::Sensor *s) { water_temp_ = s; }
  void set_display_text_sensor(text_sensor::TextSensor *s) { display_text_ = s; }
  void set_heater_sensor(binary_sensor::BinarySensor *s) { heater_ = s; }
  void set_filter1_sensor(binary_sensor::BinarySensor *s) { filter1_ = s; }
  void set_filter2_sensor(binary_sensor::BinarySensor *s) { filter2_ = s; }
  void set_filtration_sensor(binary_sensor::BinarySensor *s) { filtration_ = s; }
  void set_pump1_switch(BalboaSwitch *s) { pump1_ = s; }
  void set_pump2_switch(BalboaSwitch *s) { pump2_ = s; }
  void set_blower_switch(BalboaSwitch *s) { blower_ = s; }
  void set_light_switch(BalboaSwitch *s) { light_ = s; }
  void set_climate(BalboaClimate *c) { climate_ = c; }

  void setup() override { balboa.begin(); }
  void loop() override { balboa.loop(); }

  void update() override {
    if (water_temp_) water_temp_->publish_state(balboa.waterTemperature);
    if (display_text_) display_text_->publish_state(balboa.LCD_display.c_str());
    if (heater_) heater_->publish_state(balboa.displayHeater);
    if (filter1_) filter1_->publish_state(balboa.displayFilter1);
    if (filter2_) filter2_->publish_state(balboa.displayFilter2);
    if (filtration_) filtration_->publish_state(balboa.displayFiltration);

    if (pump1_) pump1_->publish_state(balboa.displayPump1);
    if (pump2_) pump2_->publish_state(balboa.displayPump2);
    if (blower_) blower_->publish_state(balboa.displayBlober);
    if (light_) light_->publish_state(balboa.displayLight);

    if (climate_) {
      climate_->current_temperature = balboa.waterTemperature;
      climate_->target_temperature = balboa.setTemperature;
      climate_->mode = climate::CLIMATE_MODE_HEAT;
      climate_->action = balboa.displayHeater ? climate::CLIMATE_ACTION_HEATING : climate::CLIMATE_ACTION_IDLE;
      climate_->publish_state();
    }
  }

 protected:
  sensor::Sensor *water_temp_{nullptr};
  text_sensor::TextSensor *display_text_{nullptr};
  binary_sensor::BinarySensor *heater_{nullptr}, *filter1_{nullptr}, *filter2_{nullptr}, *filtration_{nullptr};
  BalboaSwitch *pump1_{nullptr}, *pump2_{nullptr}, *blower_{nullptr}, *light_{nullptr};
  BalboaClimate *climate_{nullptr};
};

inline void BalboaSwitch::write_state(bool state) {
  if (!parent_) return;
  parent_->balboa.writeDisplayData = true;
  if (type_ == 1) parent_->balboa.writePump1 = true;
  if (type_ == 2) parent_->balboa.writePump2 = true;
  if (type_ == 3) parent_->balboa.writeBlober = true;
  if (type_ == 4) parent_->balboa.writeLight = true;
}

inline void BalboaButton::press_action() {
  if (!parent_) return;
  parent_->balboa.writeDisplayData = true;
  parent_->balboa.writeMode = true;
}

inline void BalboaClimate::control(const climate::ClimateCall &call) {
  if (call.get_target_temperature().has_value() && parent_) {
    float target = *call.get_target_temperature();
    parent_->balboa.updateTemperature(target);
    this->target_temperature = target;
    this->publish_state();
  }
}

}  // namespace balboa_gs
}  // namespace esphome
