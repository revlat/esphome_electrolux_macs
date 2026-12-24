#include "electrolux_washing_machine_macs.h"
#include "esphome/core/log.h"
#include "esphome/core/application.h"

using namespace esphome::electrolux_macs;
namespace esphome {
namespace electrolux_washing_machine_macs {

static const char *const TAG = "electrolux_washing_machine_macs";

#ifdef USE_TEXT_SENSOR
static const char *appliance_state_to_string(uint8_t state) {
  switch (state) {
    case MACS_APPLIANCE_STATE_STANDBY: return "Off";
    case MACS_APPLIANCE_STATE_IDLE: return "Idle";
    case MACS_APPLIANCE_STATE_RUNNING: return "Running";
    case MACS_APPLIANCE_STATE_FINISHED: return "Finished";
    case MACS_APPLIANCE_STATE_PAUSED: return "Paused";
    case MACS_APPLIANCE_STATE_WAITING_FOR_DOOR: return "Waiting for door";
    case MACS_APPLIANCE_STATE_PENDING_START: return "Delayed start";
    case MACS_APPLIANCE_STATE_ERROR: return "Error";
    default: return "Unknown";
  }
}

static const char *program_phase_to_string(uint8_t state, uint8_t phase) {
  if (state != MACS_APPLIANCE_STATE_RUNNING && state != MACS_APPLIANCE_STATE_PAUSED) return "Idle";
  switch (phase) {
    case 0x00: return "Idle";
    case 0x01: return "Pre-wash";
    case 0x02: return "Wash";
    case 0x03: return "Rinse";
    case 0x04: return "Spin";
    default: return "Unknown";
  }
}

void ElectroluxWashingMachineMacsComponent::publish_appliance_state_() {
  if (!this->appliance_state_text_sensor_) return;
  uint8_t state = this->appliance_state_;
  // The LR6F66486 also sends the error state without an alarm when the delayed start is paused
  if (state == MACS_APPLIANCE_STATE_ERROR && this->alarm_ == 0) state = MACS_APPLIANCE_STATE_PAUSED;
  this->appliance_state_text_sensor_->publish_state(appliance_state_to_string(state));
}
#endif

#ifdef USE_SENSOR
// 5 = full time, 1 = shortest
static float time_manager_level(uint8_t value) {
  switch (value & 0x1F) {
    case 0x01: return 5;
    case 0x02: return 4;
    case 0x08: return 3;
    case 0x10: return 2;
    case 0x00: return 1;
    default: return NAN;
  }
}
#endif

void ElectroluxWashingMachineMacsComponent::decode_ui_(uint8_t target, uint8_t source, std::vector<uint8_t> data) {  
  uint8_t msg_type_ = data[0];
  char alarm_buf[4] = {0};
  uint16_t tmp_ = 0;
  switch (msg_type_) {
    case MACS_MESSAGE_TYPE_TIME_CHANGE:
#ifdef USE_SENSOR
      switch (data[2]) {
        case MACS_TIME_CHANGE_PROGRAM_TIME:
          tmp_ = encode_uint16(data[3], data[4]);
          if (this->remaining_time_sensor_) {
            if (tmp_ == 65535) this->remaining_time_sensor_->publish_state(NAN);
            else this->remaining_time_sensor_->publish_state((float) tmp_);
          }
          break;
        case MACS_TIME_CHANGE_START_DELAY:
          tmp_ = encode_uint16(data[3], data[4]);
          if (this->start_delay_time_sensor_) {
            if (tmp_ == 65535) this->start_delay_time_sensor_->publish_state(NAN);
            else this->start_delay_time_sensor_->publish_state(((float) tmp_) / 6);
          }
          break;
        case MACS_TIME_CHANGE_TOTAL_WORK_HOURS:
          tmp_ = encode_uint16(data[3], data[4]);
          if (this->total_working_hours_sensor_) this->total_working_hours_sensor_->publish_state(((float) tmp_) / 10);
          break;
        case MACS_TIME_CHANGE_TOTAL_CYCLES:
          tmp_ = encode_uint16(data[3], data[4]);
          if (this->total_cycles_sensor_) this->total_cycles_sensor_->publish_state(tmp_);
          break;
        case MACS_TIME_CHANGE_LOAD:
          if (data.size() < 6) break;
          tmp_ = encode_uint16(data[3], data[4]);
          // 0 = not measured yet, 65535 = measuring
          if (this->load_sensor_) this->load_sensor_->publish_state((tmp_ == 0 || tmp_ == 65535) ? NAN : ((float) tmp_) / 1000);
          if (this->max_load_sensor_) this->max_load_sensor_->publish_state(data[5] == 0 ? NAN : ((float) data[5]) / 10);
          break;
      }
#endif
      break;
      
    case MACS_MESSAGE_TYPE_STATE:
      if (data.size() < 8) break;
      this->appliance_state_ = data[2];
#ifdef USE_BINARY_SENSOR
      if (this->drain_pump_binary_sensor_) this->drain_pump_binary_sensor_->publish_state((data[7] & 0x80) != 0);
#endif
#ifdef USE_TEXT_SENSOR
      this->publish_appliance_state_();
      if (this->program_phase_text_sensor_) this->program_phase_text_sensor_->publish_state(program_phase_to_string(data[2], data[3]));
#endif
      switch (data[2]) {
        case MACS_APPLIANCE_STATE_STANDBY:
#ifdef USE_BINARY_SENSOR
          if (this->powered_on_binary_sensor_) this->powered_on_binary_sensor_->publish_state(0);
          if (this->running_binary_sensor_) this->running_binary_sensor_->publish_state(0);
          if (this->door_locked_binary_sensor_) this->door_locked_binary_sensor_->publish_state(0);
          if (this->pre_wash_enabled_binary_sensor_) this->pre_wash_enabled_binary_sensor_->publish_state(false);
          if (this->stain_wash_binary_sensor_) this->stain_wash_binary_sensor_->publish_state(false);
          if (this->extra_rinse_binary_sensor_) this->extra_rinse_binary_sensor_->publish_state(false);
          if (this->soft_plus_binary_sensor_) this->soft_plus_binary_sensor_->publish_state(false);
          if (this->easy_iron_binary_sensor_) this->easy_iron_binary_sensor_->publish_state(false);
          if (this->rinse_hold_binary_sensor_) this->rinse_hold_binary_sensor_->publish_state(false);
          if (this->extra_silent_binary_sensor_) this->extra_silent_binary_sensor_->publish_state(false);
#endif
#ifdef USE_SENSOR
          if (this->remaining_time_sensor_) this->remaining_time_sensor_->publish_state(NAN);
          if (this->start_delay_time_sensor_) this->start_delay_time_sensor_->publish_state(NAN);
          if (this->selected_program_number_sensor_) this->selected_program_number_sensor_->publish_state(NAN);
          if (this->wash_temperature_sensor_) this->wash_temperature_sensor_->publish_state(NAN);
          if (this->spin_speed_sensor_) this->spin_speed_sensor_->publish_state(NAN);
          if (this->time_manager_sensor_) this->time_manager_sensor_->publish_state(NAN);
          if (this->load_sensor_) this->load_sensor_->publish_state(NAN);
          if (this->max_load_sensor_) this->max_load_sensor_->publish_state(NAN);
#endif
          break;
        case MACS_APPLIANCE_STATE_IDLE:
        case MACS_APPLIANCE_STATE_PAUSED:
        case MACS_APPLIANCE_STATE_FINISHED:
        case MACS_APPLIANCE_STATE_ERROR:
#ifdef USE_BINARY_SENSOR
          if (this->powered_on_binary_sensor_) this->powered_on_binary_sensor_->publish_state(1);
          if (this->running_binary_sensor_) this->running_binary_sensor_->publish_state(0);
#endif
          break;
        case MACS_APPLIANCE_STATE_RUNNING:
        case MACS_APPLIANCE_STATE_PENDING_START:
#ifdef USE_BINARY_SENSOR
          if (this->powered_on_binary_sensor_) this->powered_on_binary_sensor_->publish_state(1);
          if (this->running_binary_sensor_) this->running_binary_sensor_->publish_state(1);
#endif
          break;
        default:
          break;
      }
      if (this->door_locked_binary_sensor_) this->door_locked_binary_sensor_->publish_state((data[5] & 0x03) == 0);
      break;
      
    case MACS_MESSAGE_TYPE_PROGRAM_SET:
      if (data.size() < 13) break;
#ifdef USE_SENSOR
      if (this->wash_temperature_sensor_) this->wash_temperature_sensor_->publish_state((float) data[2]);
      if (this->spin_speed_sensor_) this->spin_speed_sensor_->publish_state((float) encode_uint16(0, data[3])*50);
      // byte 9 on the EW6SN347SHI, byte 11 on the LR6F66486, the other one is 0
      if (this->start_delay_time_sensor_) this->start_delay_time_sensor_->publish_state((float) (data[9] != 0 ? data[9] : data[11])*30);
      if (this->selected_program_number_sensor_) this->selected_program_number_sensor_->publish_state((float) data[12]);
      if (this->time_manager_sensor_) this->time_manager_sensor_->publish_state(time_manager_level(data[7]));
#endif
#ifdef USE_BINARY_SENSOR
      if (this->easy_iron_binary_sensor_) this->easy_iron_binary_sensor_->publish_state((data[6] & 0x01) != 0);
      if (this->stain_wash_binary_sensor_) this->stain_wash_binary_sensor_->publish_state((data[6] & 0x04) != 0);
      if (this->extra_rinse_binary_sensor_) this->extra_rinse_binary_sensor_->publish_state((data[6] & 0x10) != 0);
      if (this->soft_plus_binary_sensor_) this->soft_plus_binary_sensor_->publish_state((data[6] & 0x20) != 0);
      if (this->pre_wash_enabled_binary_sensor_) this->pre_wash_enabled_binary_sensor_->publish_state((data[7] & 0x80) != 0);
      if (this->rinse_hold_binary_sensor_) this->rinse_hold_binary_sensor_->publish_state((data[6] & 0x80) != 0);
      if (this->extra_silent_binary_sensor_) this->extra_silent_binary_sensor_->publish_state((data[6] & 0x40) != 0);
#endif
      break;
      
    case MACS_MESSAGE_TYPE_ALARM:
      if (data.size() < 3) break;
      this->alarm_ = data[2];
#ifdef USE_TEXT_SENSOR
      if (this->active_alarm_text_sensor_) {
        if(data[2] != 0) {
          sprintf(alarm_buf, "E%02X", data[2] - 1);
          this->active_alarm_text_sensor_->publish_state(alarm_buf, 3);
        } else this->active_alarm_text_sensor_->publish_state(alarm_buf, 0);
      }
      // the alarm may arrive after the state
      if (this->appliance_state_ == MACS_APPLIANCE_STATE_ERROR) this->publish_appliance_state_();
#endif
      break;
      
    default:
      break;
  }
}

void ElectroluxWashingMachineMacsComponent::decode_inverter_(uint8_t target, uint8_t source, std::vector<uint8_t> data) {
  int16_t tmp_ = 0;
  if(source == MACS_ID_INVERTER) {
    switch (data[0]) {
      case MACS_MESSAGE_TYPE_INVERTER_STATE:
  #ifdef USE_SENSOR
        tmp_ = encode_uint16(data[2], data[3]) & 0x7FFF;
        if (this->current_drum_speed_sensor_) this->current_drum_speed_sensor_->publish_state(((float) tmp_) / motor_drum_ratio_);
        
        tmp_ = encode_uint16(data[19], data[20]);
        tmp_ = (tmp_ & 0x8000) ? (uint16_t)(0u - tmp_) : tmp_;
        if (this->target_drum_speed_sensor_) this->target_drum_speed_sensor_->publish_state(((float) tmp_) / motor_drum_ratio_);
        
        if (this->current_water_temperature_sensor_) this->current_water_temperature_sensor_->publish_state((float) data[6]);
  #endif
        break;
        
      default:
        break;
    }
  } else if(target == MACS_ID_INVERTER) {
    switch (data[0]) {
      case MACS_MESSAGE_TYPE_INVERTER_STATE:
  #ifdef USE_SENSOR
        tmp_ = encode_uint16(data[2], data[3]);
        tmp_ = (tmp_ & 0x8000) ? (uint16_t)(0u - tmp_) : tmp_;
        if (this->target_drum_speed_sensor_) this->target_drum_speed_sensor_->publish_state(((float) tmp_) / motor_drum_ratio_);
  #endif
        break;
        
      default:
        break;
    }
  }
}

void ElectroluxWashingMachineMacsComponent::decode_data_(uint8_t target, uint8_t source, std::vector<uint8_t> data) {
  uint8_t endpoint = target;
  if(endpoint == MACS_ID_WM_CONTROLLER) endpoint = source;

  switch (endpoint) {
    case MACS_ID_FRONT_PANEL:
      decode_ui_(target, source, data);
      break;
    case MACS_ID_INVERTER:
      decode_inverter_(target, source, data);
      break;
    default:
      break;
  }
}

void ElectroluxWashingMachineMacsComponent::dump_config() {
  ESP_LOGCONFIG(TAG, "Electrolux Washing Machine MACS");
  esphome::electrolux_macs::ElectroluxMacsComponent::dump_config();
  ESP_LOGCONFIG(TAG, "  Motor to drum ratio = %f", this->motor_drum_ratio_);
}

}  // namespace electrolux_washing_machine_macs
}  // namespace esphome

