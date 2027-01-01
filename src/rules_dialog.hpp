/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <gtkmm.h>

namespace space_patrol {

class RulesDialog : public Gtk::Dialog {
 public:
  explicit RulesDialog(Gtk::Window& parent);
};

}  // namespace space_patrol
