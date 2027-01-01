/* SPDX-License-Identifier: Unlicense */

#include "settings.hpp"

#include <glib.h>
#include <glibmm/keyfile.h>
#include <glibmm/miscutils.h>

#include <sys/stat.h>

#include <exception>
#include <string>

namespace space_patrol {
namespace {

const char* kGroup = "space-patrol";

std::string config_dir()
{
  return Glib::build_filename(Glib::get_user_config_dir(), "space-patrol");
}

std::string config_path()
{
  return Glib::build_filename(config_dir(), "space-patrol.ini");
}

std::string file_of(const std::string& path)
{
  return path.empty() ? config_path() : path;
}

std::string get_str(Glib::KeyFile& kf, const char* key)
{
  try {
    if (kf.has_key(kGroup, key))
      return kf.get_string(kGroup, key);
  } catch (const Glib::Error&) {
  }
  return {};
}

bool parse_int(const std::string& text, int& out)
{
  if (text.empty())
    return false;
  try {
    std::size_t used = 0;
    const int value = std::stoi(text, &used);
    if (used != text.size())
      return false;
    out = value;
    return true;
  } catch (const std::exception&) {
    return false;
  }
}

}  // namespace

void Settings::load(const std::string& path)
{
  high_score = 0;
  muted = false;
  have_size = false;
  width = 0;
  height = 0;
  have_position = false;
  x = 0;
  y = 0;

  Glib::KeyFile kf;
  try {
    kf.load_from_file(file_of(path));
  } catch (const Glib::Error&) {
    return;
  }
  if (!kf.has_group(kGroup))
    return;

  int saved = 0;
  if (parse_int(get_str(kf, "high_score"), saved) && saved >= 0)
    high_score = saved;

  int mute_flag = 0;
  if (parse_int(get_str(kf, "muted"), mute_flag) && (mute_flag == 0 || mute_flag == 1))
    muted = mute_flag == 1;

  int wide = 0;
  int high = 0;
  if (parse_int(get_str(kf, "width"), wide) && parse_int(get_str(kf, "height"), high) &&
      wide >= 480 && high >= 360 && wide <= 8000 && high <= 8000) {
    have_size = true;
    width = wide;
    height = high;
  }

  int left = 0;
  int top = 0;
  if (parse_int(get_str(kf, "x"), left) && parse_int(get_str(kf, "y"), top) && left >= -8000 &&
      left <= 16000 && top >= -8000 && top <= 16000) {
    have_position = true;
    x = left;
    y = top;
  }
}

void Settings::save(const std::string& path) const
{
  const std::string file = file_of(path);
  if (path.empty())
    g_mkdir_with_parents(config_dir().c_str(), 0700);

  Glib::KeyFile kf;
  kf.set_integer(kGroup, "high_score", high_score);
  kf.set_integer(kGroup, "muted", muted ? 1 : 0);
  if (have_size) {
    kf.set_integer(kGroup, "width", width);
    kf.set_integer(kGroup, "height", height);
  } else {
    kf.set_string(kGroup, "width", "");
    kf.set_string(kGroup, "height", "");
  }
  if (have_position) {
    kf.set_integer(kGroup, "x", x);
    kf.set_integer(kGroup, "y", y);
  } else {
    kf.set_string(kGroup, "x", "");
    kf.set_string(kGroup, "y", "");
  }

  try {
    kf.save_to_file(file);
    if (path.empty())
      ::chmod(file.c_str(), 0600);
  } catch (const Glib::Error&) {
  }
}

}  // namespace space_patrol
