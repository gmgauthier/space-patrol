/* SPDX-License-Identifier: Unlicense */

#include "rules_dialog.hpp"

namespace space_patrol {
namespace {

const char* kRules =
    "Space Patrol opens paused in the battle window over Vale and shows PRESS F2 TO PLAY. "
    "F2 starts the run. The starfield moves with the cutter. "
    "Left and Right yaw. Over a world, Up speeds up and Down brakes. In open space, Up and Down "
    "climb and dive. A stopped cutter still drifts.\n\n"
    "Space switches the battle window and the system chart. On the chart, arrows steer the "
    "cursor and the dotted trajectory. A circle marks a world, moon, or station under the "
    "cursor. Left Ctrl warps to that destination. With no destination circled, Left Ctrl does "
    "nothing. After a warp to a station, Up and Down climb and dive. P pauses. S toggles "
    "shields. T switches the scanner between targets and ship systems. W switches the bomb "
    "sight in the battle window. M mutes and unmutes sound.\n\n"
    "The opening fight is over Vale. Raiders weave in the battle window and shoot back. Hold "
    "Left Ctrl to fire the pulse lasers. A pulse that meets a raider destroys it. Holding fire "
    "too long overheats the lasers and they misfire. Shields drain energy. A hit with shields "
    "down damages the hull and can damage engines, weapons, the scanner, or the radio. Damaged "
    "engines slow the cutter. Damaged weapons will not fire. A damaged scanner makes a fight "
    "harder. A damaged radio hides groups on the chart. Cockpit messages stay.\n\n"
    "The chart shows Helios, Nival, Dune, Vale, Pella, three stations, and invader groups. "
    "Groups move toward a world or a station. Warp to a group in transit to fight it in open "
    "space. A saucer group left alone over a world destroys cities. A group that reaches a "
    "station can destroy that station. Warp to a live station to dock, refuel, and repair the "
    "hull and ship systems. After "
    "the raiders, saucers attack if that group carries them. The ship computer selects the ion "
    "cannon. Pulse cannot hit a shielded saucer. The ion cannon can. Saucers drop their shields "
    "while they fire. A saucer takes two hits. After the last saucer, or after the last "
    "raider when the group has no saucers, the command ship appears. The command ship takes "
    "three hits. Each group ends with a "
    "command ship. After a few clears, new groups include saucers, groups move faster, and the "
    "chart holds more groups. Score and rank stay on screen. The run ends when energy is empty, "
    "the cutter is destroyed, every city is gone, or every station is gone.";

}  // namespace

RulesDialog::RulesDialog(Gtk::Window& parent)
    : Gtk::Dialog("Rules", parent, true)
{
  set_default_size(580, 620);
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
  scroll->set_hexpand(true);
  scroll->set_vexpand(true);
  scroll->add(*label);

  auto* close = Gtk::manage(new Gtk::Button("_Close", true));
  close->set_can_default(true);
  close->signal_clicked().connect([this]() { response(Gtk::RESPONSE_CLOSE); });

  auto* buttons = Gtk::manage(new Gtk::ButtonBox(Gtk::ORIENTATION_HORIZONTAL));
  buttons->set_layout(Gtk::BUTTONBOX_END);
  buttons->pack_start(*close, Gtk::PACK_SHRINK);

  auto* box = get_content_area();
  box->set_border_width(8);
  box->set_spacing(8);
  box->pack_start(*scroll, Gtk::PACK_EXPAND_WIDGET);
  box->pack_start(*buttons, Gtk::PACK_SHRINK);
  set_default(*close);
  show_all_children();
}

}  // namespace space_patrol
