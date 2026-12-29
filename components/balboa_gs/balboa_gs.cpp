#include "balboa_gs.h"

namespace esphome {
namespace balboa_gs {

static const char *const TAG = "balboa_gs";

void BalboaGSComponent::setup() {
  this->clock_pin_->setup();
  this->read_pin_->setup();
  this->write_pin_->setup();
  this->write_pin_->digital_write(false);

  this->clock_isr_ = this->clock_pin_->to_isr();
  this->read_isr_ = this->read_pin_->to_isr();
  this->write_isr_ = this->write_pin_->to_isr();

  this->clock_pin_->attach_interrupt(BalboaGSComponent::gpio_intr, this, gpio::INTERRUPT_ANY_EDGE);
}

void BalboaGSComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Balboa GS523DZ / VL801D:");
  LOG_PIN("  Clock Pin: ", this->clock_pin_);
  LOG_PIN("  Read Pin: ", this->read_pin_);
  LOG_PIN("  Write Pin: ", this->write_pin_);
}

void BalboaGSComponent::loop() {
  if (this->display_data_buffer_overflow_) {
    ESP_LOGW(TAG, "Display data buffer overflow detected");
    this->display_data_buffer_overflow_ = false;
  }

  if (this->display_data_buffer_ready_) {
    this->decode_display_data();
    this->display_data_buffer_ready_ = false;
    if (!this->initial_set_temp_queried_ && std::isnan(this->set_temperature_)) {
      this->initial_set_temp_queried_ = true;
      this->write_display_data_ = true;
      this->write_temp_up_ = true;
    }
  }

  if (this->update_temp_button_presses_ > 0) {
    uint32_t now = millis();
    if (now - this->button_press_timer_prev_ms_ >= BUTTON_PRESS_TIMER_MS) {
      this->button_press_timer_prev_ms_ = now;
      this->write_display_data_ = true;
      if (this->update_temp_direction_ > 0) {
        this->write_temp_up_ = true;
      } else if (this->update_temp_direction_ < 0) {
        this->write_temp_down_ = true;
      }
      this->update_temp_button_presses_--;
     }
   } else if (this->update_heating_mode_ > 0) {
    uint32_t ms = millis();
    uint32_t wait_time = (this->update_heating_mode_ == 2) ? 4000 : BUTTON_PRESS_TIMER_MS;
    if (ms - this->heating_mode_timer_prev_ms_ >= wait_time) {
      this->heating_mode_timer_prev_ms_ = ms;
      this->write_display_data_ = true;
      if (this->update_heating_mode_ % 2 == 0) this->write_temp_up_ = true;
      else this->write_mode_ = true;
      this->update_heating_mode_--;
    }
  }
}
void BalboaGSComponent::update() {
  if (!std::isnan(this->water_temperature_) && this->water_temp_ != nullptr) {
    this->water_temp_->publish_state(this->water_temperature_);
  }
  if (this->display_text_ != nullptr) {
    this->display_text_->publish_state(this->lcd_display_);
  }
  if (this->raw_bits_ != nullptr) {
    this->raw_bits_->publish_state(this->raw_status_bits_);
  }
  if (this->heating_mode_text_ != nullptr) {
    if (this->heating_mode_select_ != nullptr) {
      std::string current_mode = this->display_standard_mode_ ? "Standard" : (this->display_eco_mode_ ? "Eco" : "Sleep");
      if (!this->heating_mode_select_->has_state() || this->heating_mode_select_->current_option() != current_mode) {
       this->heating_mode_select_->publish_state(current_mode);
      }
    }
    if (this->display_standard_mode_) {
      this->heating_mode_text_->publish_state("Standard");
    } else if (this->display_eco_mode_) {
      this->heating_mode_text_->publish_state("Eco");
    } else {
      this->heating_mode_text_->publish_state("Sleep");
    }
  }
  if (this->filter_text_ != nullptr) {
    if (this->display_filter1_ && this->display_filter2_) {
      this->filter_text_->publish_state("Filter 1+2");
    } else if (this->display_filter1_) {
      this->filter_text_->publish_state("Filter 1");
    } else if (this->display_filter2_) {
      this->filter_text_->publish_state("Filter 2");
    } else if (this->display_filter_) {
      this->filter_text_->publish_state("Filter");
    } else {
      this->filter_text_->publish_state("");
    }
  }
  if (this->ampm_text_ != nullptr) {
    if (this->display_am_) {
      this->ampm_text_->publish_state("AM");
    } else if (this->display_pm_) {
      this->ampm_text_->publish_state("PM");
    } else {
      this->ampm_text_->publish_state("");
    }
  }

  if (this->heater_sensor_ != nullptr)
    this->heater_sensor_->publish_state(this->display_heater_);
  if (this->heat_icon_sensor_ != nullptr)
    this->heat_icon_sensor_->publish_state(this->display_heat_icon_);
  if (this->filter_sensor_ != nullptr)
    this->filter_sensor_->publish_state(this->display_filter_);
  if (this->filter1_sensor_ != nullptr)
    this->filter1_sensor_->publish_state(this->display_filter1_);
  if (this->filter2_sensor_ != nullptr)
    this->filter2_sensor_->publish_state(this->display_filter2_);
  if (this->filtration_sensor_ != nullptr)
    this->filtration_sensor_->publish_state(this->display_filtration_);
  if (this->display_backlight_sensor_ != nullptr)
    this->display_backlight_sensor_->publish_state(this->display_backlight_);
  if (this->standard_mode_sensor_ != nullptr)
    this->standard_mode_sensor_->publish_state(this->display_standard_mode_);
  if (this->eco_mode_sensor_ != nullptr)
    this->eco_mode_sensor_->publish_state(this->display_eco_mode_);
  if (this->colon_sensor_ != nullptr)
    this->colon_sensor_->publish_state(this->display_colon_);
  if (this->am_sensor_ != nullptr)
    this->am_sensor_->publish_state(this->display_am_);
  if (this->pm_sensor_ != nullptr)
    this->pm_sensor_->publish_state(this->display_pm_);

  if (this->pump1_ != nullptr)
    this->pump1_->publish_state(this->display_pump1_);
  if (this->pump2_ != nullptr)
    this->pump2_->publish_state(this->display_pump2_);
  if (this->blower_ != nullptr)
    this->blower_->publish_state(this->display_blower_);
  if (this->light_ != nullptr)
    this->light_->publish_state(this->display_light_);

  if (this->climate_ != nullptr && !std::isnan(this->water_temperature_)) {
    this->climate_->current_temperature = this->water_temperature_;
    if (!std::isnan(this->set_temperature_)) {
      this->climate_->target_temperature = this->set_temperature_;
    }
    this->climate_->mode =
        this->display_heater_ ? climate::CLIMATE_MODE_HEAT : climate::CLIMATE_MODE_OFF;
    this->climate_->action =
        this->display_heater_ ? climate::CLIMATE_ACTION_HEATING : climate::CLIMATE_ACTION_IDLE;

    this->climate_->publish_state();
  }
}

void BalboaGSComponent::set_target_temperature(float temp) {
  if (std::isnan(this->set_temperature_)) {
    this->set_temperature_ = temp;
  }
  float diff = temp - this->set_temperature_;
  int steps = static_cast<int>(std::round(std::abs(diff) * 2.0f));
  if (steps == 0)
    return;

  this->update_temp_button_presses_ = steps + 1;
  this->update_temp_direction_ = (diff > 0) ? 1 : -1;
  this->button_press_timer_prev_ms_ = 0;
}

void BalboaGSComponent::queue_command(uint8_t cmd_type) {
  this->write_display_data_ = true;
  switch (cmd_type) {
    case 1:
      this->write_pump1_ = true;
      break;
    case 2:
      this->write_pump2_ = true;
      break;
    case 3:
      this->write_blower_ = true;
      break;
    case 4:
      this->write_light_ = true;
      break;
    case 5:
      this->update_heating_mode_ = 2;
      this->heating_mode_timer_prev_ms_ = 0;
      break;
    case 6:
      this->write_temp_up_ = true;
      break;
    case 7:
      this->write_temp_down_ = true;
      break;
    case 8:
      this->write_time_ = true;
      break;
    default:
      break;
  }
}

void IRAM_ATTR BalboaGSComponent::gpio_intr(BalboaGSComponent *arg) {
  if (arg->display_data_buffer_ready_) return;
  uint32_t now = micros();
  if ((now - arg->clock_interrupt_time_) >= DURATION_NEW_CYCLE_US) {
    arg->data_index_ = 0;
    arg->clock_bit_counter_ = 0;
  }
  arg->clock_interrupt_time_ = now;
  if (!arg->clock_isr_.digital_read()) {
    arg->write_isr_.digital_write(false);
    return;
  }
  int cnt = arg->clock_bit_counter_;
  if (arg->write_display_data_ && cnt >= 72 && cnt <= 75) {
    bool out = (cnt == 72) || (cnt == 73 && (arg->write_temp_up_ || arg->write_temp_down_ || arg->write_blower_ || arg->write_time_)) ||
               (cnt == 74 && (arg->write_temp_up_ || arg->write_temp_down_ || arg->write_light_ || arg->write_pump2_)) ||
               (cnt == 75 && (arg->write_temp_down_ || arg->write_light_ || arg->write_pump1_ || arg->write_blower_));
    arg->write_isr_.digital_write(out);
    if (cnt == 75) {
      arg->write_display_data_ = arg->write_mode_ = arg->write_temp_up_ = arg->write_temp_down_ = false;
      arg->write_light_ = arg->write_pump1_ = arg->write_pump2_ = arg->write_blower_ = arg->write_time_ = false;
    }
  }
  if (cnt <= DISPLAY_DATA_BITS) {
    if (arg->data_index_ < DISPLAY_DATA_BUFFER_SIZE) arg->display_data_buffer_[arg->data_index_++] = arg->read_isr_.digital_read() ? 1 : 0;
    else arg->display_data_buffer_overflow_ = true;
  } else if (cnt == TOTAL_DATA_BITS) {
    arg->display_data_buffer_ready_ = true;
  }
  arg->clock_bit_counter_++;
}

char BalboaGSComponent::lookup_lcd_character(uint8_t s) {
  switch (s) {
    case 0b0000000: return ' '; case 0b1111110: return '0'; case 0b0110000: return '1';
    case 0b1101101: return '2'; case 0b1111001: return '3'; case 0b0110011: return '4';
    case 0b1011011: return '5'; case 0b1011111: return '6'; case 0b1110000: return '7';
    case 0b1111111: return '8'; case 0b1110011: return '9'; case 0b1110111: return 'A';
    case 0b1001110: return 'C'; case 0b1001111: return 'E'; case 0b1011110: return 'G';
    case 0b0110111: return 'H'; case 0b0111100: return 'J'; case 0b0001110: return 'L';
    case 0b1010100: return 'M'; case 0b1110110: return 'N'; case 0b1101011: return 'Q';
    case 0b1100110: return 'R'; case 0b0111110: return 'U'; case 0b0101010: return 'W';
    case 0b1111101: return 'a'; case 0b0011111: return 'b'; case 0b0001101: return 'c';
    case 0b0111101: return 'd'; case 0b1101111: return 'e'; case 0b1000111: return 'f';
    case 0b0010111: return 'h'; case 0b0000100: return 'i'; case 0b0000001: return 'j';
    case 0b1010111: return 'k'; case 0b0000110: return 'l'; case 0b0010100: return 'm';
    case 0b0010101: return 'n'; case 0b0011101: return 'o'; case 0b1100111: return 'p';
    case 0b0000101: return 'r'; case 0b0001111: return 't'; case 0b0011100: return 'u';
    case 0b0111011: return 'y'; default: return '-';
  }
}

void BalboaGSComponent::decode_display_data() {
  uint8_t s[4] = {0, 0, 0, 0};
  for (int i = 1; i <= 28; i++) s[(i - 1) / 7] = (s[(i - 1) / 7] << 1) | (display_data_buffer_[i] & 1);
  char ch[4] = {lookup_lcd_character(s[3]), lookup_lcd_character(s[2]), lookup_lcd_character(s[1]), lookup_lcd_character(s[0])};
  for (int i = 29; i <= 71; i++) raw_status_bits_[i - 29] = display_data_buffer_[i] ? '1' : '0';
  raw_status_bits_[43] = '\0';

  display_colon_ = display_data_buffer_[30];
  display_backlight_ = display_data_buffer_[33];
  display_filter1_ = display_data_buffer_[36];
  display_filter2_ = display_data_buffer_[37];
  display_heater_ = display_heat_icon_ = display_data_buffer_[39];
  display_button_ = display_data_buffer_[40];
  display_blower_ = display_data_buffer_[42];
  display_filter_ = display_data_buffer_[43];
  display_filtration_ = display_data_buffer_[44];
  display_light_ = display_data_buffer_[47];
  display_pump1_ = display_data_buffer_[48];
  display_pump2_ = display_data_buffer_[49];
  display_standard_mode_ = display_data_buffer_[59];
  display_eco_mode_ = display_data_buffer_[60];
  display_pm_ = display_data_buffer_[61];
  display_am_ = display_data_buffer_[63];

  if (display_filtration_ && ch[2] != 'L' && ch[2] != 't' && ch[0] >= '0' && ch[0] <= '9') {
    float val = (ch[0] - '0') * 10.0f + (ch[1] - '0') + (ch[2] - '0') * 0.1f;
    if (display_button_) set_temperature_ = val;
    else if (val > 0.0f) water_temperature_ = val;
    snprintf(lcd_display_, sizeof(lcd_display_), "%c%c.%c%c", ch[0], ch[1], ch[2], ch[3]);
  } else if (display_colon_) {
    snprintf(lcd_display_, sizeof(lcd_display_), "%c%c:%c%c", ch[0], ch[1], ch[2], ch[3]);
  } else {
    if (ch[1] == '5') ch[1] = 'S';
    if (ch[3] == 'p') ch[3] = 'P';
    snprintf(lcd_display_, sizeof(lcd_display_), "%c%c%c%c", ch[0], ch[1], ch[2], ch[3]);
  }
}

void BalboaSwitch::write_state(bool state) {
  if (parent_ != nullptr) { parent_->queue_command(type_); publish_state(state); }
}
void BalboaButton::press_action() { if (parent_ != nullptr) parent_->queue_command(type_); }
void BalboaClimate::control(const climate::ClimateCall &call) {
  if (call.get_target_temperature().has_value() && parent_ != nullptr) {
    float t = *call.get_target_temperature();
    parent_->set_target_temperature(t);
    target_temperature = t;
    publish_state();
  }
}

void BalboaGSComponent::set_heating_mode(const std::string &mode) {
  int current = this->display_standard_mode_ ? 0 : (this->display_eco_mode_ ? 1 : 2);
  int target = (mode == "Standard") ? 0 : ((mode == "Eco") ? 1 : 2);
  int steps = (target - current + 3) % 3;
  if (steps == 0) return;
  this->update_heating_mode_ = steps * 2;
  this->heating_mode_timer_prev_ms_ = 0;
}

void BalboaSelect::control(const std::string &value) {
  if (this->parent_ != nullptr) {
    this->parent_->set_heating_mode(value);
    this->publish_state(value);
  }
}
}  // namespace balboa_gs
}  // namespace esphome

