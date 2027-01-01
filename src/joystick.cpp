/* SPDX-License-Identifier: Unlicense */

#include "joystick.hpp"

#include <fcntl.h>
#include <linux/joystick.h>
#include <unistd.h>

#include <cerrno>
#include <utility>

namespace space_patrol {

Joystick::Joystick(std::string path)
    : path_(std::move(path))
{
}

Joystick::~Joystick()
{
  close_device();
}

void Joystick::set_path(std::string path)
{
  close_device();
  path_ = std::move(path);
  axis_x_ = 0;
  axis_y_ = 0;
  yaw_ = 0;
  vert_ = 0;
  fire_ = false;
}

void Joystick::poll()
{
  if (path_.empty())
    return;
  if (fd_ < 0)
    try_open();
  if (fd_ < 0)
    return;

  js_event event{};
  for (;;) {
    const ssize_t n = ::read(fd_, &event, sizeof(event));
    if (n == static_cast<ssize_t>(sizeof(event))) {
      const unsigned char kind = static_cast<unsigned char>(event.type & ~JS_EVENT_INIT);
      if (kind == JS_EVENT_AXIS)
        apply_axis(event.number, event.value);
      else if (kind == JS_EVENT_BUTTON)
        apply_button(event.number, event.value != 0);
      continue;
    }
    if (n < 0 && (errno == EAGAIN || errno == EWOULDBLOCK))
      return;
    close_device();
    return;
  }
}

void Joystick::apply_axis(int number, int value)
{
  if (number == 0)
    axis_x_ = value;
  else if (number == 1)
    axis_y_ = value;
  else
    return;
  refresh_axes();
}

void Joystick::apply_button(int number, bool down)
{
  if (number == 0)
    fire_ = down;
}

void Joystick::close_device()
{
  if (fd_ >= 0) {
    ::close(fd_);
    fd_ = -1;
  }
}

void Joystick::try_open()
{
  if (path_.empty())
    return;
  fd_ = ::open(path_.c_str(), O_RDONLY | O_NONBLOCK);
}

void Joystick::refresh_axes()
{
  if (axis_x_ > kDeadzone)
    yaw_ = 1;
  else if (axis_x_ < -kDeadzone)
    yaw_ = -1;
  else
    yaw_ = 0;

  /* Linux joystick Y grows down. Up is the same as the Up arrow. */
  if (axis_y_ < -kDeadzone)
    vert_ = 1;
  else if (axis_y_ > kDeadzone)
    vert_ = -1;
  else
    vert_ = 0;
}

}  // namespace space_patrol
