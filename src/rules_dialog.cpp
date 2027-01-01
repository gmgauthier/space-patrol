/* SPDX-License-Identifier: Unlicense */

#include "rules_dialog.hpp"

namespace space_patrol {
namespace {

const char* kRules =
    "Space Patrol opens in the battle window over Vale. The starfield moves with the cutter. "
    "Left and Right yaw. Over a world, Up speeds up and Down brakes. In open space, Up and Down "
    "climb and dive. A stopped cutter still drifts.\n\n"
    "Space switches the battle window and the system chart. Left Ctrl fires, or warps when the "
    "chart has a destination. P pauses. S toggles shields. T switches the scanner. W switches "
    "the bomb sight. Fire does not change a run in this window yet.\n\n"
    "The chart will show Helios, Nival, Dune, Vale, Pella, three stations, and invader groups. "
    "Each group ends with a command ship. Saucers join later groups. The run ends when energy "
    "is empty, the cutter is destroyed, every city is gone, or every station is gone.";

}  // namespace

RulesDialog::RulesDialog(Gtk::Window& parent)
    : Gtk::Dialog("Rules", parent, true)
{
  set_default_size(460, 360);
  add_button("_Close", Gtk::RESPONSE_CLOSE);
  set_default_response(Gtk::RESPONSE_CLOSE);

  auto* label = Gtk::manage(new Gtk::Label(kRules));
  label->set_line_wrap(true);
  label->set_max_width_chars(54);
  label->set_xalign(0.0f);
  label->set_margin_start(12);
  label->set_margin_end(12);
  label->set_margin_top(12);
  label->set_margin_bottom(12);

  auto* scroll = Gtk::manage(new Gtk::ScrolledWindow());
  scroll->set_policy(Gtk::POLICY_NEVER, Gtk::POLICY_AUTOMATIC);
  scroll->add(*label);

  get_content_area()->pack_start(*scroll, Gtk::PACK_EXPAND_WIDGET);
  show_all_children();
}

}  // namespace space_patrol
