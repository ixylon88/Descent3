// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#pragma once

#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <optional>
#include <string>
#include <vector>

namespace D3 {

// Main thread only. No allocations, file I/O or clock reads in the per-draw hooks.
class DemoBenchmark {
public:
  struct Counters {
    int64_t search_us = 0;
    int64_t prepare_us = 0;
    uint32_t candidates = 0;
    uint32_t visible_cells = 0;
    uint32_t draw_calls = 0;
    uint64_t vertex_bytes = 0;
    uint32_t terrain_draw_calls = 0;
    uint64_t terrain_vertex_bytes = 0;
  };

  struct View {
    int width, height;
    float fov, terrain_distance, pixel_error;
    int object_complexity;
  };

  struct Run {
    std::string revision, build, demo;
    int level;
    bool vsync_requested;
    int configured_frame_limit_ms;
  };

  void Start();
  bool Active() const { return active_; }
  void BeginFrame();
  Counters *Current() { return sampling_ ? &counters_ : nullptr; }
  void Present(int64_t now_us, const View &view);
  void Interrupt();
  void Reset();

  // On normal EOF only. Returns the new directory, or an empty path for no
  // intervals. File errors propagate to the caller, outside the measured loop.
  std::filesystem::path Export(const std::filesystem::path &root, const Run &run) const;

private:
  struct Sample {
    uint64_t frame;
    int64_t elapsed_us;
    Counters counters;
    View view;
  };

  // Bound memory independently of the length of the input demo.
  static constexpr std::size_t MaxSamples = 65536;
  bool active_ = false, sampling_ = false;
  uint64_t frame_ = 0, omitted_ = 0;
  std::optional<int64_t> previous_us_;
  Counters counters_;
  std::vector<Sample> samples_;
};

extern DemoBenchmark demo_benchmark;

} // namespace D3
