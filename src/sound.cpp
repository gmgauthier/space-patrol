/* SPDX-License-Identifier: Unlicense */

#include "sound.hpp"
#include "world.hpp"

#include <gst/app/gstappsrc.h>
#include <gst/gst.h>

#include <unistd.h>

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>

namespace space_patrol {
namespace {

constexpr int kRate = 22050;
constexpr double kPi = 3.14159265358979323846;

short clip_sample(double value)
{
  if (value > 32767.0)
    return 32767;
  if (value < -32768.0)
    return -32768;
  return static_cast<short>(value);
}

std::vector<short> tone(double freq, double seconds, double amp, double decay)
{
  const int frames = std::max(1, static_cast<int>(seconds * kRate));
  std::vector<short> out(static_cast<std::size_t>(frames));
  for (int i = 0; i < frames; ++i) {
    const double t = static_cast<double>(i) / kRate;
    const double env = std::exp(-decay * t);
    out[static_cast<std::size_t>(i)] = clip_sample(amp * env * std::sin(2.0 * kPi * freq * t));
  }
  return out;
}

std::vector<short> sweep(double start, double end, double seconds, double amp)
{
  const int frames = std::max(1, static_cast<int>(seconds * kRate));
  std::vector<short> out(static_cast<std::size_t>(frames));
  double phase = 0;
  for (int i = 0; i < frames; ++i) {
    const double u = static_cast<double>(i) / frames;
    const double freq = start + (end - start) * u;
    phase += 2.0 * kPi * freq / kRate;
    const double env = (1.0 - u) * (1.0 - u);
    out[static_cast<std::size_t>(i)] = clip_sample(amp * env * std::sin(phase));
  }
  return out;
}

std::vector<short> noise_burst(double seconds, double amp)
{
  const int frames = std::max(1, static_cast<int>(seconds * kRate));
  std::vector<short> out(static_cast<std::size_t>(frames));
  std::uint32_t seed = 0xC0FFEEu;
  for (int i = 0; i < frames; ++i) {
    seed = seed * 1664525u + 1013904223u;
    const double n = (static_cast<int>(seed >> 16) / 32768.0) - 1.0;
    const double u = static_cast<double>(i) / frames;
    out[static_cast<std::size_t>(i)] = clip_sample(amp * (1.0 - u) * n);
  }
  return out;
}

std::vector<short> hull_explosion()
{
  const int frames = std::max(1, static_cast<int>(0.30 * kRate));
  std::vector<short> out(static_cast<std::size_t>(frames));
  std::uint32_t seed = 0x51A7B00Bu;
  double rumble = 0;
  for (int i = 0; i < frames; ++i) {
    seed = seed * 1664525u + 1013904223u;
    const double n = (static_cast<int>(seed >> 16) / 32768.0) - 1.0;
    rumble = rumble * 0.86 + n * 0.14;
    const double t = static_cast<double>(i) / kRate;
    const double u = static_cast<double>(i) / frames;
    const double env = (1.0 - u) * (1.0 - u);
    const double thump = std::sin(2.0 * kPi * 54.0 * t) * std::exp(-7.0 * t);
    out[static_cast<std::size_t>(i)] = clip_sample(17000.0 * env * (0.72 * rumble + 0.55 * thump));
  }
  return out;
}

std::vector<short> warp_swoosh()
{
  const int frames = std::max(1, static_cast<int>(0.62 * kRate));
  std::vector<short> out(static_cast<std::size_t>(frames));
  std::uint32_t seed = 0xA11CE5u;
  double phase = 0;
  double air = 0;
  for (int i = 0; i < frames; ++i) {
    seed = seed * 1664525u + 1013904223u;
    const double n = (static_cast<int>(seed >> 16) / 32768.0) - 1.0;
    air = air * 0.78 + n * 0.22;
    const double u = static_cast<double>(i) / frames;
    const double freq = 180.0 + 800.0 * u;
    phase += 2.0 * kPi * freq / kRate;
    const double env = std::sin(kPi * u);
    out[static_cast<std::size_t>(i)] =
        clip_sample(12000.0 * env * (0.78 * std::sin(phase) + 0.22 * air));
  }
  return out;
}

std::vector<short> engine_loop()
{
  const int frames = kRate;
  std::vector<short> out(static_cast<std::size_t>(frames));
  std::uint32_t seed = 0x51F15EEDu;
  double rumble = 0;
  for (int i = 0; i < frames; ++i) {
    seed = seed * 1664525u + 1013904223u;
    const double n = (static_cast<int>(seed >> 16) / 32768.0) - 1.0;
    rumble = rumble * 0.92 + n * 0.08;
    const double t = static_cast<double>(i) / kRate;
    const double hum =
        0.35 * std::sin(2.0 * kPi * 62.0 * t) + 0.18 * std::sin(2.0 * kPi * 93.0 * t);
    out[static_cast<std::size_t>(i)] = clip_sample(4200.0 * (hum + rumble));
  }
  return out;
}

std::vector<short> alarm_loop()
{
  const int frames = kRate / 2;
  std::vector<short> out(static_cast<std::size_t>(frames));
  for (int i = 0; i < frames; ++i) {
    const double t = static_cast<double>(i) / kRate;
    const double freq = (i < frames / 2) ? 880.0 : 660.0;
    const double env = 0.55 + 0.45 * std::sin(2.0 * kPi * 8.0 * t);
    out[static_cast<std::size_t>(i)] = clip_sample(9000.0 * env * std::sin(2.0 * kPi * freq * t));
  }
  return out;
}

}  // namespace

bool alarm_wanted(double energy, double hull, bool lost, bool paused, bool muted)
{
  if (lost || paused || muted)
    return false;
  const bool energy_low = energy <= World::kEnergyLow && energy > 0.0;
  const bool hull_low = hull <= World::kHullLow && hull > 0.0;
  return energy_low || hull_low;
}

Sound::Sound()
{
  engine_ = engine_loop();
  alarm_ = alarm_loop();
  pulse_ = sweep(920.0, 420.0, 0.09, 14000.0);
  ion_ = sweep(280.0, 740.0, 0.14, 15000.0);
  misfire_ = tone(140.0, 0.07, 7000.0, 18.0);
  destroyed_ = noise_burst(0.22, 16000.0);
  hit_ = hull_explosion();
  warp_ = warp_swoosh();
  game_over_ = sweep(360.0, 90.0, 0.70, 14000.0);
}

Sound::~Sound()
{
  close();
}

void Sound::locate_plugins() const
{
  if (g_getenv("GST_PLUGIN_PATH") != nullptr)
    return;
  char path[4096];
  const ssize_t n = ::readlink("/proc/self/exe", path, sizeof(path) - 1);
  if (n <= 0)
    return;
  path[n] = '\0';
  std::string exe(path);
  const auto slash = exe.rfind('/');
  if (slash == std::string::npos)
    return;
  const std::string plugins = exe.substr(0, slash) + "/../lib/gstreamer-1.0";
  if (::access(plugins.c_str(), R_OK) == 0)
    g_setenv("GST_PLUGIN_PATH", plugins.c_str(), TRUE);
}

bool Sound::make_pipeline(const char* sink_name)
{
  GstElement* pipeline = gst_pipeline_new("space-patrol-sound");
  GstElement* src = gst_element_factory_make("appsrc", "space-patrol-src");
  GstElement* convert = gst_element_factory_make("audioconvert", "space-patrol-convert");
  GstElement* resample = gst_element_factory_make("audioresample", "space-patrol-resample");
  GstElement* sink = gst_element_factory_make(sink_name, "space-patrol-sink");
  if (pipeline == nullptr || src == nullptr || convert == nullptr || resample == nullptr ||
      sink == nullptr) {
    if (pipeline != nullptr)
      gst_object_unref(pipeline);
    if (src != nullptr)
      gst_object_unref(src);
    if (convert != nullptr)
      gst_object_unref(convert);
    if (resample != nullptr)
      gst_object_unref(resample);
    if (sink != nullptr)
      gst_object_unref(sink);
    return false;
  }

  GstCaps* caps = gst_caps_new_simple("audio/x-raw", "format", G_TYPE_STRING, "S16LE", "layout",
                                      G_TYPE_STRING, "interleaved", "rate", G_TYPE_INT, kRate,
                                      "channels", G_TYPE_INT, 1, nullptr);
  g_object_set(src, "caps", caps, "format", GST_FORMAT_TIME, "is-live", TRUE, "do-timestamp", TRUE,
               nullptr);
  gst_caps_unref(caps);
  if (g_strcmp0(sink_name, "fakesink") == 0)
    g_object_set(sink, "sync", FALSE, nullptr);

  gst_bin_add_many(GST_BIN(pipeline), src, convert, resample, sink, nullptr);
  if (!gst_element_link_many(src, convert, resample, sink, nullptr)) {
    gst_object_unref(pipeline);
    return false;
  }

  g_signal_connect(src, "need-data", G_CALLBACK(&Sound::on_need_data), this);
  if (gst_element_set_state(pipeline, GST_STATE_PLAYING) == GST_STATE_CHANGE_FAILURE) {
    gst_element_set_state(pipeline, GST_STATE_NULL);
    gst_object_unref(pipeline);
    return false;
  }

  pipeline_ = pipeline;
  appsrc_ = src;
  return true;
}

bool Sound::open()
{
  close();
  locate_plugins();
  gst_init(nullptr, nullptr);

  if (const char* forced = g_getenv("SPACE_PATROL_AUDIO_SINK")) {
    ready_ = make_pipeline(forced);
    return ready_;
  }
  if (make_pipeline("pulsesink")) {
    ready_ = true;
    return true;
  }
  ready_ = make_pipeline("alsasink");
  return ready_;
}

void Sound::close()
{
  if (pipeline_ != nullptr) {
    gst_element_set_state(pipeline_, GST_STATE_NULL);
    gst_object_unref(pipeline_);
  }
  pipeline_ = nullptr;
  appsrc_ = nullptr;
  ready_ = false;
}

void Sound::set_muted(bool muted)
{
  std::lock_guard<std::mutex> guard(lock_);
  muted_ = muted;
  if (muted_) {
    engine_on_ = false;
    alarm_on_ = false;
    voices_.clear();
    voice_at_.clear();
  }
}

void Sound::toggle_muted()
{
  bool next = false;
  {
    std::lock_guard<std::mutex> guard(lock_);
    next = !muted_;
  }
  set_muted(next);
}

bool Sound::muted() const
{
  std::lock_guard<std::mutex> guard(lock_);
  return muted_;
}

bool Sound::engine_on() const
{
  std::lock_guard<std::mutex> guard(lock_);
  return engine_on_;
}

bool Sound::alarm_on() const
{
  std::lock_guard<std::mutex> guard(lock_);
  return alarm_on_;
}

std::vector<Cue> Sound::heard() const
{
  std::lock_guard<std::mutex> guard(lock_);
  return heard_;
}

void Sound::set_engine(bool on, double speed, bool chart)
{
  std::lock_guard<std::mutex> guard(lock_);
  engine_on_ = on && !muted_;
  speed_ = speed;
  chart_ = chart;
}

void Sound::set_alarm(bool on)
{
  std::lock_guard<std::mutex> guard(lock_);
  const bool next = on && !muted_;
  if (next && !alarm_on_)
    heard_.push_back(Cue::Alarm);
  alarm_on_ = next;
}

void Sound::play(Cue cue)
{
  std::lock_guard<std::mutex> guard(lock_);
  if (muted_ || cue == Cue::Alarm)
    return;
  const std::vector<short>* clip = nullptr;
  switch (cue) {
    case Cue::Pulse:
      clip = &pulse_;
      break;
    case Cue::Ion:
      clip = &ion_;
      break;
    case Cue::Misfire:
      clip = &misfire_;
      break;
    case Cue::Destroyed:
      clip = &destroyed_;
      break;
    case Cue::Hit:
      clip = &hit_;
      break;
    case Cue::Warp:
      clip = &warp_;
      break;
    case Cue::GameOver:
      clip = &game_over_;
      break;
    case Cue::Alarm:
      break;
  }
  if (clip == nullptr)
    return;
  voices_.push_back(clip);
  voice_at_.push_back(0);
  heard_.push_back(cue);
}

void Sound::clear_heard()
{
  std::lock_guard<std::mutex> guard(lock_);
  heard_.clear();
}

void Sound::on_need_data(GstElement* src, unsigned length, void* user)
{
  auto* self = static_cast<Sound*>(user);
  self->fill(length);
  (void)src;
}

void Sound::fill(unsigned length)
{
  if (appsrc_ == nullptr || length == 0)
    return;
  const int frames = static_cast<int>(length / sizeof(short));
  GstBuffer* buffer = gst_buffer_new_allocate(nullptr, length, nullptr);
  GstMapInfo map;
  if (!gst_buffer_map(buffer, &map, GST_MAP_WRITE)) {
    gst_buffer_unref(buffer);
    return;
  }
  mix_into(reinterpret_cast<short*>(map.data), frames);
  gst_buffer_unmap(buffer, &map);
  gst_app_src_push_buffer(GST_APP_SRC(appsrc_), buffer);
}

void Sound::mix_into(short* out, int frames)
{
  std::lock_guard<std::mutex> guard(lock_);
  for (int i = 0; i < frames; ++i) {
    double sample = 0;
    if (!muted_ && engine_on_ && !engine_.empty()) {
      const double pitch = chart_ ? 0.72 : (0.62 + 0.28 * speed_);
      const double amp = chart_ ? 0.28 : (0.34 + 0.16 * std::min(speed_, 3.2));
      engine_phase_ += pitch;
      if (engine_phase_ >= static_cast<double>(engine_.size()))
        engine_phase_ -= static_cast<double>(engine_.size());
      sample += amp * engine_[static_cast<std::size_t>(engine_phase_)];
    }
    if (!muted_ && alarm_on_ && !alarm_.empty()) {
      alarm_phase_ += 1.0;
      if (alarm_phase_ >= static_cast<double>(alarm_.size()))
        alarm_phase_ -= static_cast<double>(alarm_.size());
      sample += alarm_[static_cast<std::size_t>(alarm_phase_)];
    }
    for (std::size_t v = 0; v < voices_.size(); ++v) {
      const std::vector<short>& clip = *voices_[v];
      const int at = voice_at_[v];
      if (at >= 0 && at < static_cast<int>(clip.size()))
        sample += clip[static_cast<std::size_t>(at)];
      ++voice_at_[v];
    }
    out[i] = clip_sample(sample);
  }
  std::size_t keep = 0;
  for (std::size_t v = 0; v < voices_.size(); ++v) {
    if (voice_at_[v] < static_cast<int>(voices_[v]->size())) {
      voices_[keep] = voices_[v];
      voice_at_[keep] = voice_at_[v];
      ++keep;
    }
  }
  voices_.resize(keep);
  voice_at_.resize(keep);
}

}  // namespace space_patrol
