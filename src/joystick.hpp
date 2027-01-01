/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>

namespace space_patrol {

/* One stick and one button. Axis 0 is yaw, axis 1 is speed or climb, button 0 fires. */
class Joystick {
 public:
  static constexpr int kDeadzone = 8000;
  static constexpr const char* kDefaultPath = "/dev/input/js0";

  explicit Joystick(std::string path = kDefaultPath);
  ~Joystick();

  Joystick(const Joystick&) = delete;
  Joystick& operator=(const Joystick&) = delete;

  void set_path(std::string path);
  void poll();
  void apply_axis(int number, int value);
  void apply_button(int number, bool down);

  int yaw() const
  {
    return yaw_;
  }
  int vert() const
  {
    return vert_;
  }
  bool fire() const
  {
    return fire_;
  }
  bool open() const
  {
    return fd_ >= 0;
  }

 private:
  void close_device();
  void try_open();
  void refresh_axes();

  std::string path_;
  int fd_ = -1;
  int axis_x_ = 0;
  int axis_y_ = 0;
  int yaw_ = 0;
  int vert_ = 0;
  bool fire_ = false;
};

}  // namespace space_patrol
