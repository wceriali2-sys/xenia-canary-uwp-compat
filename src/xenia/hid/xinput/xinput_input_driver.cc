/**
 ******************************************************************************
 * Xenia : Xbox 360 Emulator Research Project                                 *
 ******************************************************************************
 * Copyright 2013 Ben Vanik. All rights reserved.                             *
 * Released under the BSD license - see LICENSE in the root for more details. *
 ******************************************************************************
 */

#include "xenia/hid/xinput/xinput_input_driver.h"

// Must be included before xinput.h to avoid windows.h conflicts:
#include "xenia/base/platform_win.h"

#include <winsock2.h>  // NOLINT(build/include_order)
#include <ws2tcpip.h>  // NOLINT(build/include_order)
#include <xinput.h>    // NOLINT(build/include_order)

#include <algorithm>
#include <cstdlib>
#include <cstring>

#include "xenia/base/clock.h"
#include "xenia/base/logging.h"
#include "xenia/hid/hid_flags.h"

#pragma comment(lib, "ws2_32.lib")

#if XE_PLATFORM_WINRT
#include "xenia-canary-uwp/window_uwp.h"
#endif

namespace xe {
namespace hid {
namespace xinput {

XInputInputDriver::XInputInputDriver(xe::ui::Window* window,
                                     size_t window_z_order)
    : InputDriver(window, window_z_order),
      module_(nullptr),
      XInputGetCapabilities_(nullptr),
      XInputGetState_(nullptr),
      XInputGetStateEx_(nullptr),
      XInputGetKeystroke_(nullptr),
      XInputSetState_(nullptr),
      XInputEnable_(nullptr),
      dsu_socket_(static_cast<uintptr_t>(INVALID_SOCKET)),
      dsu_wsa_started_(false),
      dsu_last_subscribe_ms_(0),
      dsu_last_recv_ms_(0),
      dsu_packet_number_(0),
      dsu_buttons_(0),
      dsu_left_trigger_(0),
      dsu_right_trigger_(0),
      dsu_thumb_lx_(0),
      dsu_thumb_ly_(0),
      dsu_thumb_rx_(0),
      dsu_thumb_ry_(0) {}

XInputInputDriver::~XInputInputDriver() {
  ShutdownDsu();
  if (module_) {
    FreeLibrary((HMODULE)module_);
    module_ = nullptr;
    XInputGetCapabilities_ = nullptr;
    XInputGetState_ = nullptr;
    XInputGetStateEx_ = nullptr;
    XInputGetKeystroke_ = nullptr;
    XInputSetState_ = nullptr;
    XInputEnable_ = nullptr;
  }

#if XE_PLATFORM_WINRT
  static_cast<xe::ui::UWPWindow*>(window())->ClearXInputDriver();
#endif
}

X_STATUS XInputInputDriver::Setup() {
  HMODULE module = LoadLibraryW(L"xinput1_4.dll");
  if (!module) {
    return X_STATUS_DLL_NOT_FOUND;
  }

  // Support guide button with XInput using XInputGetStateEx
  // https://source.winehq.org/git/wine.git/?a=commit;h=de3591ca9803add117fbacb8abe9b335e2e44977
  auto const XInputGetStateEx = (LPCSTR)100;

  // Required.
  auto xigc = GetProcAddress(module, "XInputGetCapabilities");
  auto xigs = GetProcAddress(module, "XInputGetState");
  auto xigsEx = GetProcAddress(module, XInputGetStateEx);
  auto xigk = GetProcAddress(module, "XInputGetKeystroke");
  auto xiss = GetProcAddress(module, "XInputSetState");

  // Not required.
  auto xie = GetProcAddress(module, "XInputEnable");

  // Only fail when we don't have the bare essentials;
  if (!xigc || !xigs || !xigk || !xiss) {
    FreeLibrary(module);
    return X_STATUS_PROCEDURE_NOT_FOUND;
  }

  module_ = module;
  XInputGetCapabilities_ = xigc;
  XInputGetState_ = xigs;
  XInputGetStateEx_ = xigsEx;
  XInputGetKeystroke_ = xigk;
  XInputSetState_ = xiss;
  XInputEnable_ = xie;

#if XE_PLATFORM_WINRT
  static_cast<xe::ui::UWPWindow*>(window())->SetXInputDriver(this);
#endif

  if (cvars::dsu_enabled) {
    InitDsu();
  }

  return X_STATUS_SUCCESS;
}

static uint32_t DsuCrc32(const uint8_t* data, size_t len) {
  uint32_t crc = 0xFFFFFFFFu;
  for (size_t i = 0; i < len; ++i) {
    crc ^= data[i];
    for (int bit = 0; bit < 8; ++bit) {
      crc = (crc >> 1) ^ (0xEDB88320u & (0u - (crc & 1u)));
    }
  }
  return ~crc;
}

static int16_t DsuAxisToThumb(uint8_t val) {
  int32_t scaled = (static_cast<int32_t>(val) - 128) * 256;
  return static_cast<int16_t>(std::clamp(scaled, -32768, 32767));
}

void XInputInputDriver::InitDsu() {
  if (dsu_socket_ != static_cast<uintptr_t>(INVALID_SOCKET)) {
    return;
  }
  WSADATA wsa_data{};
  if (!dsu_wsa_started_) {
    if (WSAStartup(MAKEWORD(2, 2), &wsa_data) != 0) {
      XELOGW("DSU: WSAStartup failed ({})", WSAGetLastError());
      return;
    }
    dsu_wsa_started_ = true;
  }
  SOCKET sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_UDP);
  if (sock == INVALID_SOCKET) {
    XELOGW("DSU: socket() failed ({})", WSAGetLastError());
    return;
  }
  u_long nonblocking = 1;
  ioctlsocket(sock, FIONBIO, &nonblocking);

  sockaddr_in local_addr{};
  local_addr.sin_family = AF_INET;
  local_addr.sin_addr.s_addr = htonl(INADDR_ANY);
  local_addr.sin_port = 0;
  bind(sock, reinterpret_cast<const sockaddr*>(&local_addr),
       sizeof(local_addr));

  dsu_socket_ = static_cast<uintptr_t>(sock);
  dsu_last_subscribe_ms_ = 0;
  XELOGI("DSU: UDP client initialized (target {}:{}, player={}, slot={})",
         cvars::dsu_host, cvars::dsu_port, cvars::dsu_local_player,
         cvars::dsu_slot);
}

void XInputInputDriver::ShutdownDsu() {
  if (dsu_socket_ != static_cast<uintptr_t>(INVALID_SOCKET)) {
    closesocket(static_cast<SOCKET>(dsu_socket_));
    dsu_socket_ = static_cast<uintptr_t>(INVALID_SOCKET);
  }
  if (dsu_wsa_started_) {
    WSACleanup();
    dsu_wsa_started_ = false;
  }
}

bool XInputInputDriver::IsDsuTargetUser(uint32_t user_index) const {
  return cvars::dsu_enabled &&
         user_index == static_cast<uint32_t>(cvars::dsu_local_player);
}

bool XInputInputDriver::IsDsuConnected() const {
  if (!cvars::dsu_enabled || dsu_last_recv_ms_ == 0) {
    return false;
  }
  return (xe::Clock::QueryHostUptimeMillis() - dsu_last_recv_ms_) < 3000;
}

void XInputInputDriver::PollDsu() {
  if (!cvars::dsu_enabled) {
    return;
  }
  if (dsu_socket_ == static_cast<uintptr_t>(INVALID_SOCKET)) {
    InitDsu();
    if (dsu_socket_ == static_cast<uintptr_t>(INVALID_SOCKET)) {
      return;
    }
  }

  SOCKET sock = static_cast<SOCKET>(dsu_socket_);
  const uint64_t now = xe::Clock::QueryHostUptimeMillis();

  // Send Cemuhook 0x100002 data subscription every ~1 second.
  if (dsu_last_subscribe_ms_ == 0 || (now - dsu_last_subscribe_ms_) >= 1000) {
    dsu_last_subscribe_ms_ = now;
    sockaddr_in dest{};
    dest.sin_family = AF_INET;
    dest.sin_port = htons(static_cast<uint16_t>(cvars::dsu_port));
    if (inet_pton(AF_INET, cvars::dsu_host.c_str(), &dest.sin_addr) == 1) {
      uint8_t req[28]{};
      req[0] = 'D';
      req[1] = 'S';
      req[2] = 'U';
      req[3] = 'C';
      const uint16_t version = 1001;
      const uint16_t body_len = 12;  // 4B msg_type + 8B payload
      const uint32_t client_id = 0x58454E49u;
      const uint32_t msg_type = 0x00100002u;
      std::memcpy(req + 4, &version, 2);
      std::memcpy(req + 6, &body_len, 2);
      std::memcpy(req + 12, &client_id, 4);
      std::memcpy(req + 16, &msg_type, 4);
      req[20] = 1;  // flags: subscribe by slot
      req[21] = static_cast<uint8_t>(cvars::dsu_slot & 3);
      const uint32_t crc = DsuCrc32(req, sizeof(req));
      std::memcpy(req + 8, &crc, 4);
      sendto(sock, reinterpret_cast<const char*>(req), sizeof(req), 0,
             reinterpret_cast<const sockaddr*>(&dest), sizeof(dest));
    }
  }

  // Drain all queued UDP packets to always apply the latest controller state.
  uint8_t buf[256];
  for (int i = 0; i < 32; ++i) {
    sockaddr_in from{};
    int from_len = sizeof(from);
    int recvd = recvfrom(sock, reinterpret_cast<char*>(buf), sizeof(buf), 0,
                         reinterpret_cast<sockaddr*>(&from), &from_len);
    if (recvd < 56) {
      if (recvd <= 0) {
        break;
      }
      continue;
    }
    if (buf[0] != 'D' || buf[1] != 'S' || buf[2] != 'U' || buf[3] != 'S') {
      continue;
    }
    uint32_t msg_type = 0;
    std::memcpy(&msg_type, buf + 16, 4);
    if (msg_type != 0x00100002u) {
      continue;
    }
    if (buf[20] != static_cast<uint8_t>(cvars::dsu_slot & 3)) {
      continue;
    }
    if (buf[21] != 2 || buf[31] == 0) {
      continue;
    }

    const uint8_t b1 = buf[36];
    const uint8_t b2 = buf[37];
    const uint8_t home = buf[38];
    const uint8_t lx = buf[40];
    const uint8_t ly = buf[41];
    const uint8_t rx = buf[42];
    const uint8_t ry = buf[43];
    const uint8_t r2_analog = buf[54];
    const uint8_t l2_analog = buf[55];

    uint16_t buttons = 0;
    if (b1 & (1 << 0)) buttons |= 0x0020;  // SHARE -> BACK
    if (b1 & (1 << 1)) buttons |= 0x0040;  // L3 -> LEFT_THUMB
    if (b1 & (1 << 2)) buttons |= 0x0080;  // R3 -> RIGHT_THUMB
    if (b1 & (1 << 3)) buttons |= 0x0010;  // START
    if (b1 & (1 << 4)) buttons |= 0x0001;  // DPAD_UP
    if (b1 & (1 << 5)) buttons |= 0x0008;  // DPAD_RIGHT
    if (b1 & (1 << 6)) buttons |= 0x0002;  // DPAD_DOWN
    if (b1 & (1 << 7)) buttons |= 0x0004;  // DPAD_LEFT

    if (b2 & (1 << 2)) buttons |= 0x0100;  // L1 -> LEFT_SHOULDER
    if (b2 & (1 << 3)) buttons |= 0x0200;  // R1 -> RIGHT_SHOULDER
    if (b2 & (1 << 4)) buttons |= 0x8000;  // Y (Triangle)
    if (b2 & (1 << 5)) buttons |= 0x1000;  // B (Circle) -> Xbox A
    if (b2 & (1 << 6)) buttons |= 0x2000;  // A (Cross)  -> Xbox B
    if (b2 & (1 << 7)) buttons |= 0x4000;  // X (Square)
    if (home && cvars::guide_button) buttons |= 0x0400;  // GUIDE

    const uint8_t lt = l2_analog ? l2_analog : ((b2 & (1 << 0)) ? 255 : 0);
    const uint8_t rt = r2_analog ? r2_analog : ((b2 & (1 << 1)) ? 255 : 0);
    const int16_t tlx = DsuAxisToThumb(lx);
    const int16_t tly = DsuAxisToThumb(ly);
    const int16_t trx = DsuAxisToThumb(rx);
    const int16_t try_val = DsuAxisToThumb(ry);

    if (buttons != dsu_buttons_ || lt != dsu_left_trigger_ ||
        rt != dsu_right_trigger_ || tlx != dsu_thumb_lx_ ||
        tly != dsu_thumb_ly_ || trx != dsu_thumb_rx_ ||
        try_val != dsu_thumb_ry_) {
      ++dsu_packet_number_;
    }

    dsu_buttons_ = buttons;
    dsu_left_trigger_ = lt;
    dsu_right_trigger_ = rt;
    dsu_thumb_lx_ = tlx;
    dsu_thumb_ly_ = tly;
    dsu_thumb_rx_ = trx;
    dsu_thumb_ry_ = try_val;
    dsu_last_recv_ms_ = now;
  }
}

constexpr uint64_t SKIP_INVALID_CONTROLLER_TIME = 1100;
static uint64_t last_invalid_time[4];

static DWORD should_skip(uint32_t user_index) {
  uint64_t time = last_invalid_time[user_index];
  if (time) {
    uint64_t deltatime = xe::Clock::QueryHostUptimeMillis() - time;

    if (deltatime < SKIP_INVALID_CONTROLLER_TIME) {
      return ERROR_DEVICE_NOT_CONNECTED;
    }
    last_invalid_time[user_index] = 0;
  }
  return 0;
}

static void set_skip(uint32_t user_index) {
  last_invalid_time[user_index] = xe::Clock::QueryHostUptimeMillis();
}

X_RESULT XInputInputDriver::GetCapabilities(uint32_t user_index, uint32_t flags,
                                            X_INPUT_CAPABILITIES* out_caps) {
  const bool dsu_target = IsDsuTargetUser(user_index);
  if (dsu_target) {
    PollDsu();
  }
  DWORD skipper = should_skip(user_index);
  if (skipper) {
    if (dsu_target && IsDsuConnected()) {
      std::memset(out_caps, 0, sizeof(*out_caps));
      out_caps->type = XINPUT_DEVTYPE_GAMEPAD;
      out_caps->sub_type = XINPUT_DEVSUBTYPE_GAMEPAD;
      out_caps->gamepad.buttons = 0xF3FF;
      out_caps->gamepad.left_trigger = 0xFF;
      out_caps->gamepad.right_trigger = 0xFF;
      out_caps->gamepad.thumb_lx = -64;
      out_caps->gamepad.thumb_ly = -64;
      out_caps->gamepad.thumb_rx = -64;
      out_caps->gamepad.thumb_ry = -64;
      return X_ERROR_SUCCESS;
    }
    return skipper;
  }
  XINPUT_CAPABILITIES native_caps;
  auto xigc = (decltype(&XInputGetCapabilities))XInputGetCapabilities_;
  DWORD result =
      xigc(user_index, flags & ~X_INPUT_DEVTYPE::XINPUT_DEVTYPE_KEYBOARD,
           &native_caps);
  if (result) {
    if (result == ERROR_DEVICE_NOT_CONNECTED) {
      set_skip(user_index);
      if (dsu_target && IsDsuConnected()) {
        std::memset(out_caps, 0, sizeof(*out_caps));
        out_caps->type = XINPUT_DEVTYPE_GAMEPAD;
        out_caps->sub_type = XINPUT_DEVSUBTYPE_GAMEPAD;
        out_caps->gamepad.buttons = 0xF3FF;
        out_caps->gamepad.left_trigger = 0xFF;
        out_caps->gamepad.right_trigger = 0xFF;
        out_caps->gamepad.thumb_lx = -64;
        out_caps->gamepad.thumb_ly = -64;
        out_caps->gamepad.thumb_rx = -64;
        out_caps->gamepad.thumb_ry = -64;
        return X_ERROR_SUCCESS;
      }
    }
    return result;
  }

  out_caps->type = native_caps.Type;
  out_caps->sub_type = native_caps.SubType;
  out_caps->flags = native_caps.Flags;
  out_caps->gamepad.buttons = native_caps.Gamepad.wButtons;
  out_caps->gamepad.left_trigger = native_caps.Gamepad.bLeftTrigger;
  out_caps->gamepad.right_trigger = native_caps.Gamepad.bRightTrigger;
  out_caps->gamepad.thumb_lx = native_caps.Gamepad.sThumbLX;
  out_caps->gamepad.thumb_ly = native_caps.Gamepad.sThumbLY;
  out_caps->gamepad.thumb_rx = native_caps.Gamepad.sThumbRX;
  out_caps->gamepad.thumb_ry = native_caps.Gamepad.sThumbRY;
  out_caps->vibration.left_motor_speed = native_caps.Vibration.wLeftMotorSpeed;
  out_caps->vibration.right_motor_speed =
      native_caps.Vibration.wRightMotorSpeed;

  return result;
}

X_RESULT XInputInputDriver::GetState(uint32_t user_index,
                                     X_INPUT_STATE* out_state) {
  const bool dsu_target = IsDsuTargetUser(user_index);
  if (dsu_target) {
    PollDsu();
  }
  DWORD skipper = should_skip(user_index);
  if (skipper) {
    if (dsu_target && IsDsuConnected()) {
      out_state->packet_number = dsu_packet_number_;
      out_state->gamepad.buttons = dsu_buttons_;
      out_state->gamepad.left_trigger = dsu_left_trigger_;
      out_state->gamepad.right_trigger = dsu_right_trigger_;
      out_state->gamepad.thumb_lx = dsu_thumb_lx_;
      out_state->gamepad.thumb_ly = dsu_thumb_ly_;
      out_state->gamepad.thumb_rx = dsu_thumb_rx_;
      out_state->gamepad.thumb_ry = dsu_thumb_ry_;
      return X_ERROR_SUCCESS;
    }
    return skipper;
  }

  // Added padding in case we are using XInputGetStateEx
  struct {
    XINPUT_STATE state;
    unsigned int dwPaddingReserved;
  } native_state;

  // If the guide button is enabled use XInputGetStateEx, otherwise use the
  // default XInputGetState.
  auto xigs = cvars::guide_button ? (decltype(&XInputGetState))XInputGetStateEx_
                                  : (decltype(&XInputGetState))XInputGetState_;

  DWORD result = xigs(user_index, &native_state.state);
  if (result) {
    if (result == ERROR_DEVICE_NOT_CONNECTED) {
      set_skip(user_index);
      if (dsu_target && IsDsuConnected()) {
        out_state->packet_number = dsu_packet_number_;
        out_state->gamepad.buttons = dsu_buttons_;
        out_state->gamepad.left_trigger = dsu_left_trigger_;
        out_state->gamepad.right_trigger = dsu_right_trigger_;
        out_state->gamepad.thumb_lx = dsu_thumb_lx_;
        out_state->gamepad.thumb_ly = dsu_thumb_ly_;
        out_state->gamepad.thumb_rx = dsu_thumb_rx_;
        out_state->gamepad.thumb_ry = dsu_thumb_ry_;
        return X_ERROR_SUCCESS;
      }
    }
    return result;
  }

  out_state->packet_number = native_state.state.dwPacketNumber;
  out_state->gamepad.buttons = native_state.state.Gamepad.wButtons;
  out_state->gamepad.left_trigger = native_state.state.Gamepad.bLeftTrigger;
  out_state->gamepad.right_trigger = native_state.state.Gamepad.bRightTrigger;
  out_state->gamepad.thumb_lx = native_state.state.Gamepad.sThumbLX;
  out_state->gamepad.thumb_ly = native_state.state.Gamepad.sThumbLY;
  out_state->gamepad.thumb_rx = native_state.state.Gamepad.sThumbRX;
  out_state->gamepad.thumb_ry = native_state.state.Gamepad.sThumbRY;

  if (dsu_target && IsDsuConnected()) {
    out_state->packet_number =
        out_state->packet_number + dsu_packet_number_;
    out_state->gamepad.buttons =
        static_cast<uint16_t>(out_state->gamepad.buttons | dsu_buttons_);
    out_state->gamepad.left_trigger = std::max<uint8_t>(
        out_state->gamepad.left_trigger, dsu_left_trigger_);
    out_state->gamepad.right_trigger = std::max<uint8_t>(
        out_state->gamepad.right_trigger, dsu_right_trigger_);
    if (std::abs(dsu_thumb_lx_) > 4096) out_state->gamepad.thumb_lx = dsu_thumb_lx_;
    if (std::abs(dsu_thumb_ly_) > 4096) out_state->gamepad.thumb_ly = dsu_thumb_ly_;
    if (std::abs(dsu_thumb_rx_) > 4096) out_state->gamepad.thumb_rx = dsu_thumb_rx_;
    if (std::abs(dsu_thumb_ry_) > 4096) out_state->gamepad.thumb_ry = dsu_thumb_ry_;
  }

  return result;
}

X_RESULT XInputInputDriver::SetState(uint32_t user_index,
                                     X_INPUT_VIBRATION* vibration) {
  const bool dsu_target = IsDsuTargetUser(user_index);
  DWORD skipper = should_skip(user_index);
  if (skipper) {
    if (dsu_target && IsDsuConnected()) {
      return X_ERROR_SUCCESS;
    }
    return skipper;
  }
  XINPUT_VIBRATION native_vibration;
  native_vibration.wLeftMotorSpeed = vibration->left_motor_speed;
  native_vibration.wRightMotorSpeed = vibration->right_motor_speed;
  auto xiss = (decltype(&XInputSetState))XInputSetState_;
  DWORD result = xiss(user_index, &native_vibration);
  if (result == ERROR_DEVICE_NOT_CONNECTED) {
    set_skip(user_index);
    if (dsu_target && IsDsuConnected()) {
      return X_ERROR_SUCCESS;
    }
  }
  return result;
}

X_RESULT XInputInputDriver::GetKeystroke(uint32_t user_index, uint32_t flags,
                                         X_INPUT_KEYSTROKE* out_keystroke) {
  // We may want to filter flags/user_index before sending to native.
  // flags is reserved on desktop.
  DWORD result;

  // XInputGetKeystroke on Windows has a bug where it will return
  // ERROR_SUCCESS (0) even if the device is not connected:
  // https://stackoverflow.com/questions/23669238/xinputgetkeystroke-returning-error-success-while-controller-is-unplugged
  //
  // So we first check if the device is connected via XInputGetCapabilities, so
  // we are not passing back an uninitialized X_INPUT_KEYSTROKE structure.
  // If any user (0xFF) is polled this bug does not occur but GetCapabilities
  // would fail so we need to skip it.
  if (user_index != XUserIndexAny) {
    XINPUT_CAPABILITIES caps;
    auto xigc = (decltype(&XInputGetCapabilities))XInputGetCapabilities_;
    result = xigc(user_index, 0, &caps);
    if (result) {
      if (IsDsuTargetUser(user_index) && IsDsuConnected()) {
        return X_ERROR_EMPTY;
      }
      return result;
    }
  }

  XINPUT_KEYSTROKE native_keystroke;
  auto xigk = (decltype(&XInputGetKeystroke))XInputGetKeystroke_;
  result = xigk(user_index, 0, &native_keystroke);
  if (result) {
    return result;
  }

  out_keystroke->virtual_key = native_keystroke.VirtualKey;
  out_keystroke->unicode = native_keystroke.Unicode;
  out_keystroke->flags = native_keystroke.Flags;
  out_keystroke->user_index = native_keystroke.UserIndex;
  out_keystroke->hid_code = native_keystroke.HidCode;
  // X_ERROR_EMPTY if no new keys
  // X_ERROR_DEVICE_NOT_CONNECTED if no device
  // X_ERROR_SUCCESS if key
  return result;
}

InputType XInputInputDriver::GetInputType() const {
  return InputType::Controller;
}

}  // namespace xinput
}  // namespace hid
}  // namespace xe
