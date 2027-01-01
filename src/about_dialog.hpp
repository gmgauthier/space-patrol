/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace space_patrol {

class AboutDialog : public Gtk::Dialog {
 public:
  explicit AboutDialog(Gtk::Window& parent);
};

}  // namespace space_patrol
