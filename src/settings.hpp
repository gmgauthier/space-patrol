/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <string>

namespace space_patrol {

struct Settings {
  int high_score = 0;
  bool muted = false;
  bool have_size = false;
  int width = 0;
  int height = 0;
  bool have_position = false;
  int x = 0;
  int y = 0;

  void load(const std::string& path = {});
  void save(const std::string& path = {}) const;
};

}  // namespace space_patrol
