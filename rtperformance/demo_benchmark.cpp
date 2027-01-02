// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#include "demo_benchmark.h"

#include <algorithm>
#include <fstream>
#include <iomanip>
#include <locale>

namespace D3 {

DemoBenchmark demo_benchmark;

void DemoBenchmark::Start() {
  Reset();
  samples_.reserve(MaxSamples);
  active_ = true;
}

void DemoBenchmark::Reset() { *this = DemoBenchmark{}; }

void DemoBenchmark::BeginFrame() {
  if (!active_)
    return;
  if (sampling_) // No swap on the previous frame. Do not bridge the gap.
    Interrupt();
  ++frame_;
  counters_ = {};
  sampling_ = true;
}

void DemoBenchmark::Interrupt() {
  previous_us_.reset();
  sampling_ = false;
}

void DemoBenchmark::Present(int64_t now_us, const View &view) {
  if (!sampling_)
    return;

  // The first swap after loading or resuming only establishes a baseline.
  if (previous_us_ && now_us > *previous_us_) {
    if (samples_.size() < MaxSamples)
      samples_.push_back({frame_, now_us - *previous_us_, counters_, view});
    else
      ++omitted_;
  }
  previous_us_ = now_us;
  sampling_ = false;
}

namespace {
std::ofstream OpenCsv(const std::filesystem::path &path) {
  std::ofstream out;
  out.exceptions(std::ios::badbit | std::ios::failbit);
  out.imbue(std::locale::classic());
  out.open(path);
  out << std::fixed << std::setprecision(3);
  return out;
}
} // namespace

std::filesystem::path DemoBenchmark::Export(const std::filesystem::path &root, const Run &run) const {
  if (samples_.empty())
    return {};

  std::filesystem::create_directories(root);
  std::filesystem::path dir;
  // Claim a fresh directory even for consecutive replays of the same demo.
  for (uint64_t id = 1; ; ++id) {
    dir = root / ("run-" + std::to_string(id));
    if (std::filesystem::create_directory(dir))
      break;
  }

  auto frames = OpenCsv(dir / "frames.csv");
  frames << "demo_frame,frame_ms,terrain_search_ms,terrain_prepare_ms,terrain_candidates,visible_cells,"
            "draw_calls,vertex_bytes,terrain_draw_calls,terrain_vertex_bytes,width,height,fov_deg,"
            "terrain_distance,pixel_error,object_complexity\n";
  std::vector<int64_t> times;
  times.reserve(samples_.size());
  for (const auto &s : samples_) {
    const auto &c = s.counters;
    const auto &v = s.view;
    times.push_back(s.elapsed_us);
    frames << s.frame << ',' << s.elapsed_us / 1000.0 << ',' << c.search_us / 1000.0 << ',' << c.prepare_us / 1000.0
           << ',' << c.candidates << ',' << c.visible_cells << ',' << c.draw_calls << ',' << c.vertex_bytes << ','
           << c.terrain_draw_calls << ',' << c.terrain_vertex_bytes << ',' << v.width << ',' << v.height << ','
           << v.fov << ',' << v.terrain_distance << ',' << v.pixel_error << ',' << v.object_complexity << '\n';
  }
  frames.close();

  std::sort(times.begin(), times.end());
  const std::size_t n = times.size();
  const double median_ms = (times[(n - 1) / 2] / 1000.0 + times[n / 2] / 1000.0) / 2;
  const double p99_ms = times[(99 * n - 1) / 100] / 1000.0; // nearest rank, one-based ceil(0.99*n)
  auto summary = OpenCsv(dir / "summary.csv");
  summary << "revision,build,demo,level,vsync_requested,configured_frame_limit_ms,demo_frames,samples,omitted,"
             "median_ms,p99_ms,max_ms\n"
          << std::quoted(run.revision, '"', '"') << ',' << run.build << ',' << std::quoted(run.demo, '"', '"') << ','
          << run.level << ',' << run.vsync_requested << ',' << run.configured_frame_limit_ms << ',' << frame_ << ','
          << n << ',' << omitted_ << ',' << median_ms << ',' << p99_ms << ',' << times.back() / 1000.0 << '\n';
  summary.close();
  return dir;
}

} // namespace D3
