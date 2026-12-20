/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#ifndef XENIA_HID_XINPUT_XINPUT_INPUT_DRIVER_H_
#define XENIA_HID_XINPUT_XINPUT_INPUT_DRIVER_H_

#include <cstdint>

#include "xenia/hid/input_driver.h"

namespace xe {
namespace hid {
namespace xinput {

class XInputInputDriver final : public InputDriver {
 public:
  explicit XInputInputDriver(xe::ui::Window* window, size_t window_z_order);
  ~XInputInputDriver() override;

  X_STATUS Setup() override;

  X_RESULT GetCapabilities(uint32_t user_index, uint32_t flags,
                           X_INPUT_CAPABILITIES* out_caps) override;
  X_RESULT GetState(uint32_t user_index, X_INPUT_STATE* out_state) override;
  X_RESULT SetState(uint32_t user_index, X_INPUT_VIBRATION* vibration) override;
  X_RESULT GetKeystroke(uint32_t user_index, uint32_t flags,
                        X_INPUT_KEYSTROKE* out_keystroke) override;
  virtual InputType GetInputType() const override;

 private:
  void InitDsu();
  void ShutdownDsu();
  void PollDsu();
  bool IsDsuTargetUser(uint32_t user_index) const;
  bool IsDsuConnected() const;

  void* module_;
  void* XInputGetCapabilities_;
  void* XInputGetState_;
  void* XInputGetStateEx_;
  void* XInputGetKeystroke_;
  void* XInputSetState_;
  void* XInputEnable_;

  uintptr_t dsu_socket_;
  bool dsu_wsa_started_;
  uint64_t dsu_last_subscribe_ms_;
  uint64_t dsu_last_recv_ms_;
  uint32_t dsu_packet_number_;
  uint16_t dsu_buttons_;
  uint8_t dsu_left_trigger_;
  uint8_t dsu_right_trigger_;
  int16_t dsu_thumb_lx_;
  int16_t dsu_thumb_ly_;
  int16_t dsu_thumb_rx_;
  int16_t dsu_thumb_ry_;
};

}  // namespace xinput
}  // namespace hid
}  // namespace xe

#endif  // XENIA_HID_XINPUT_XINPUT_INPUT_DRIVER_H_
