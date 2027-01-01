/* SPDX-License-Identifier: Unlicense */

#pragma once

#include <mutex>
#include <string>
#include <vector>

typedef struct _GstElement GstElement;

namespace space_patrol {

enum class Cue { Pulse, Ion, Misfire, Destroyed, Hit, Warp, Alarm, GameOver };

bool alarm_wanted(double energy, double hull, bool lost, bool paused, bool muted);

/* GStreamer playback of original generated effects. Headless tests use fakesink. */
class Sound {
 public:
  Sound();
  ~Sound();

  Sound(const Sound&) = delete;
  Sound& operator=(const Sound&) = delete;

  bool open();
  void close();
  bool ready() const
  {
    return ready_;
  }

  void set_muted(bool muted);
  void toggle_muted();
  bool muted() const;
  void set_engine(bool on, double speed, bool chart);
  void set_alarm(bool on);
  void play(Cue cue);

  bool engine_on() const;
  bool alarm_on() const;
  std::vector<Cue> heard() const;
  void clear_heard();

 private:
  static void on_need_data(GstElement* src, unsigned length, void* user);
  void fill(unsigned length);
  void mix_into(short* out, int frames);
  bool make_pipeline(const char* sink_name);
  void locate_plugins() const;

  GstElement* pipeline_ = nullptr;
  GstElement* appsrc_ = nullptr;
  bool ready_ = false;
  bool muted_ = false;
  bool engine_on_ = false;
  bool alarm_on_ = false;
  bool chart_ = false;
  double speed_ = 1.15;
  double engine_phase_ = 0;
  double alarm_phase_ = 0;
  std::vector<short> engine_;
  std::vector<short> alarm_;
  std::vector<short> pulse_;
  std::vector<short> ion_;
  std::vector<short> misfire_;
  std::vector<short> destroyed_;
  std::vector<short> hit_;
  std::vector<short> warp_;
  std::vector<short> game_over_;
  std::vector<int> voice_at_;
  std::vector<const std::vector<short>*> voices_;
  std::vector<Cue> heard_;
  mutable std::mutex lock_;
};

}  // namespace space_patrol
