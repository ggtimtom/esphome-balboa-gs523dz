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

  this->clock_pin_->attach_interrupt(BalboaGSComponent::gpio_intr, this, gpio::INTERRUPT_RISING_EDGE);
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
    if (this->display_standard_mode_) {
      this->heating_mode_text_->publish_state("Standard");
    } else if (this->display_eco_mode_) {
      this->heating_mode_text_->publish_state("Eco");
    } else {
      this->heating_mode_text_->publish_state("");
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
    this->climate_->mode = climate::CLIMATE_MODE_HEAT;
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
      this->display_light_ = !this->display_light_;
      break;
    case 5:
      this->write_mode_ = true;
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
  uint32_t now = micros();
  if ((now - arg->clock_interrupt_time_) >= DURATION_NEW_CYCLE_US) {
    arg->clock_bit_counter_ = 0;
    arg->data_index_ = 0;
  }
  arg->clock_interrupt_time_ = now;

  if (arg->clock_bit_counter_ < DISPLAY_DATA_BITS) {
    if (arg->data_index_ < DISPLAY_DATA_BUFFER_SIZE) {
      arg->display_data_buffer_[arg->data_index_] = arg->read_isr_.digital_read() ? 1 : 0;
      arg->data_index_++;
    } else {
      arg->display_data_buffer_overflow_ = true;
    }

    if (arg->clock_bit_counter_ == (DISPLAY_DATA_BITS - 1)) {
      arg->display_data_buffer_ready_ = true;
    }
  } else if (arg->clock_bit_counter_ < TOTAL_DATA_BITS && arg->write_display_data_) {
    uint8_t bit_pos = arg->clock_bit_counter_ - DISPLAY_DATA_BITS;
    bool write_val = false;

    if (arg->write_temp_up_ && (bit_pos == 0 || bit_pos == 2))
      write_val = true;
    else if (arg->write_temp_down_ && (bit_pos == 1 || bit_pos == 2))
      write_val = true;
    else if (arg->write_light_ && (bit_pos == 0 || bit_pos == 1))
      write_val = true;
    else if (arg->write_pump1_ && bit_pos == 0)
      write_val = true;
    else if (arg->write_pump2_ && bit_pos == 1)
      write_val = true;
    else if (arg->write_blower_ && bit_pos == 2)
      write_val = true;
    else if (arg->write_mode_ && bit_pos == 3)
      write_val = true;
    else if (arg->write_time_ && (bit_pos == 0 || bit_pos == 1 || bit_pos == 2))
      write_val = true;

    arg->write_isr_.digital_write(write_val);

    if (arg->clock_bit_counter_ == (TOTAL_DATA_BITS - 1)) {
      arg->write_isr_.digital_write(false);
      arg->write_display_data_ = false;
      arg->write_temp_up_ = false;
      arg->write_temp_down_ = false;
      arg->write_light_ = false;
      arg->write_pump1_ = false;
      arg->write_pump2_ = false;
      arg->write_blower_ = false;
      arg->write_mode_ = false;
      arg->write_time_ = false;
    }
  }

  arg->clock_bit_counter_++;
}

char BalboaGSComponent::lookup_lcd_character(uint8_t seg) {
  switch (seg) {
    case 0b1111110: return '0';
    case 0b0110000: return '1';
    case 0b1101101: return '2';
    case 0b1111001: return '3';
    case 0b0110011: return '4';
    case 0b1011011: return '5';
    case 0b1011111: return '6';
    case 0b1110000: return '7';
    case 0b1111111: return '8';
    case 0b1111011: return '9';
    case 0b1110111: return 'A';
    case 0b0011111: return 'B';
    case 0b1001110: return 'C';
    case 0b0111101: return 'D';
    case 0b1001111: return 'E';
    case 0b1000111: return 'F';
    case 0b1011110: return 'G';
    case 0b0110111: return 'H';
    case 0b0000110: return 'I';
    case 0b0111100: return 'J';
    case 0b0001110: return 'L';
    case 0b0010101: return 'N';
    case 0b0011101: return 'O';
    case 0b1100111: return 'P';
    case 0b0000101: return 'R';
    case 0b0001111: return 'T';
    case 0b0111110: return 'U';
    case 0b0111011: return 'Y';
    case 0b0000001: return '-';
    case 0b0000000: return ' ';
    default: return '?';
  }
}

void BalboaGSComponent::decode_display_data() {
  uint8_t seg[4] = {0, 0, 0, 0};
  for (int c = 0; c < 4; c++) {
    for (int b = 0; b < 7; b++) {
      seg[c] = (seg[c] << 1) | (this->display_data_buffer_[c * 7 + b] & 0x01);
    }
    this->lcd_display_[c] = this->lookup_lcd_character(seg[c]);
  }

  this->display_colon_ = this->display_data_buffer_[30];
  if (this->display_colon_) {
    char d0 = this->lcd_display_[0];
    char d1 = this->lcd_display_[1];
    char d2 = this->lcd_display_[2];
    char d3 = this->lcd_display_[3];
    this->lcd_display_[0] = d0;
    this->lcd_display_[1] = d1;
    this->lcd_display_[2] = ':';
    this->lcd_display_[3] = d2;
    this->lcd_display_[4] = d3;
    this->lcd_display_[5] = '\0';
  } else {
    this->lcd_display_[4] = '\0';
  }

  for (int i = 29; i <= 70; i++) {
    this->raw_status_bits_[i - 29] = this->display_data_buffer_[i] ? '1' : '0';
  }
  this->raw_status_bits_[42] = '\0';

  this->display_button_ = this->display_data_buffer_[29];
  this->display_backlight_ = this->display_data_buffer_[33];
  this->display_filter1_ = this->display_data_buffer_[36];
  this->display_filter2_ = this->display_data_buffer_[37];
  this->display_heat_icon_ = this->display_data_buffer_[39];
  this->display_filter_ = this->display_data_buffer_[43];
  this->display_filtration_ = this->display_data_buffer_[44];
  this->display_heater_ = this->display_data_buffer_[47];
  this->display_pump1_ = this->display_data_buffer_[48];
  this->display_standard_mode_ = this->display_data_buffer_[59];
  this->display_pump2_ = this->display_data_buffer_[59];
  this->display_blower_ = this->display_data_buffer_[60];
  this->display_eco_mode_ = this->display_data_buffer_[60];
  this->display_pm_ = this->display_data_buffer_[61];
  this->display_am_ = this->display_data_buffer_[63];

  if (!this->display_colon_ && (this->lcd_display_[3] == 'C' || this->lcd_display_[3] == 'F')) {
    char num_str[5] = {this->lcd_display_[0], this->lcd_display_[1], '.', this->lcd_display_[2], '\0'};
    char *endptr = nullptr;
    float parsed_temp = std::strtof(num_str, &endptr);
    if (endptr != num_str && parsed_temp > 5.0f && parsed_temp < 45.0f) {
      if (this->display_button_) {
        this->set_temperature_ = parsed_temp;
      } else {
        this->water_temperature_ = parsed_temp;
      }
    }
  }
}

void BalboaSwitch::write_state(bool state) {
  if (this->parent_ != nullptr) {
    this->parent_->queue_command(this->type_);
  }
}

void BalboaButton::press_action() {
  if (this->parent_ != nullptr) {
    this->parent_->queue_command(this->type_);
  }
}

void BalboaClimate::control(const climate::ClimateCall &call) {
  if (call.get_target_temperature().has_value() && this->parent_ != nullptr) {
    float target = *call.get_target_temperature();
    this->parent_->set_target_temperature(target);
    this->target_temperature = target;
    this->publish_state();
  }
}

}  // namespace balboa_gs
}  // namespace esphome
