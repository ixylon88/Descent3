// SPDX-License-Identifier: GPL-3.0-or-later
// Descent3-Revival

#include "demo_benchmark.h"

#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>

#include <gtest/gtest.h>

namespace {
namespace fs = std::filesystem;
using D3::DemoBenchmark;

class DemoBenchmarkTest : public testing::Test {
protected:
  DemoBenchmark bench;
  const DemoBenchmark::View view{1920, 1200, 70, 1280, 2, 1};
  const DemoBenchmark::Run run{"abc123", "Release", "Flight, \"A\".dem", 15, false, 16};
  fs::path root;

  void SetUp() override {
    for (unsigned i = 0; ; ++i) {
      auto path = fs::temp_directory_path() / ("d3-benchmark-test-" + std::to_string(i));
      if (fs::create_directory(path)) {
        root = path;
        break;
      }
    }
  }

  void TearDown() override {
    if (!root.empty())
      fs::remove_all(root);
  }

  void Frame(int64_t us) {
    bench.BeginFrame();
    bench.Present(us, view);
  }

  static std::string Read(const fs::path &path) {
    std::ifstream in(path);
    EXPECT_TRUE(in);
    return {std::istreambuf_iterator<char>(in), {}};
  }
};

TEST_F(DemoBenchmarkTest, DisabledOrAbortedPlaybackLeavesNoSamples) {
  Frame(0);
  Frame(5000);
  EXPECT_FALSE(bench.Active());
  EXPECT_EQ(bench.Current(), nullptr);
  EXPECT_TRUE(bench.Export(root, run).empty());
  bench.Start();
  Frame(10);
  EXPECT_TRUE(bench.Export(root, run).empty());
  Frame(100);
  bench.Reset();
  EXPECT_FALSE(bench.Active());
  EXPECT_TRUE(bench.Export(root, run).empty());
  EXPECT_TRUE(fs::is_empty(root));
}

TEST_F(DemoBenchmarkTest, CountsOnlyTheCurrentFrameAndWritesMilliseconds) {
  bench.Start();
  Frame(1000000);
  bench.BeginFrame();
  ASSERT_NE(bench.Current(), nullptr);
  *bench.Current() = {125, 750, 8, 6, 51, 4400, 12, 1320};
  bench.Present(1016667, view);
  EXPECT_EQ(bench.Current(), nullptr);
  bench.Present(1020000, view); // Another swap without a new demo frame.
  Frame(1041667);
  const auto dir = bench.Export(root, run);
  ASSERT_FALSE(dir.empty());
  EXPECT_EQ(Read(dir / "frames.csv"),
            "demo_frame,frame_ms,terrain_search_ms,terrain_prepare_ms,terrain_candidates,visible_cells,"
            "draw_calls,vertex_bytes,terrain_draw_calls,terrain_vertex_bytes,width,height,fov_deg,"
            "terrain_distance,pixel_error,object_complexity\n"
            "2,16.667,0.125,0.750,8,6,51,4400,12,1320,1920,1200,70.000,1280.000,2.000,1\n"
            "3,25.000,0.000,0.000,0,0,0,0,0,0,1920,1200,70.000,1280.000,2.000,1\n");
}

TEST_F(DemoBenchmarkTest, PauseAndMissingSwapBreakTheTimingChain) {
  bench.Start();
  Frame(1000);
  bench.BeginFrame();
  bench.Interrupt();
  bench.Present(5000000, view);
  Frame(5000100);
  bench.BeginFrame(); // Skipped frame without a presentation.
  Frame(6000000);
  Frame(6010000);
  const auto dir = bench.Export(root, run);
  ASSERT_FALSE(dir.empty());
  EXPECT_NE(Read(dir / "frames.csv").find("\n6,10.000,"), std::string::npos);
  EXPECT_NE(Read(dir / "summary.csv").find(",1,0,10.000,10.000,10.000\n"), std::string::npos);
}

TEST_F(DemoBenchmarkTest, MedianAndNearestRankP99UseSortedIntervals) {
  bench.Start();
  int64_t now = 0;
  Frame(now);
  for (int i = 100; i > 0; --i) {
    now += i * 1000;
    Frame(now);
  }
  const auto dir = bench.Export(root, run);
  ASSERT_FALSE(dir.empty());
  EXPECT_EQ(Read(dir / "summary.csv"),
            "revision,build,demo,level,vsync_requested,configured_frame_limit_ms,demo_frames,samples,omitted,"
            "median_ms,p99_ms,max_ms\n"
            "\"abc123\",Release,\"Flight, \"\"A\"\".dem\",15,0,16,101,100,0,50.500,99.000,100.000\n");
}

TEST_F(DemoBenchmarkTest, ReplayingStartsFreshAndPreservesThePreviousRun) {
  bench.Start();
  Frame(1000);
  Frame(2500);
  const auto first = bench.Export(root, run);
  bench.Start();
  Frame(85000);
  Frame(89000);
  const auto second = bench.Export(root, run);
  ASSERT_NE(first, second);
  EXPECT_NE(Read(first / "summary.csv").find(",1,0,1.500,1.500,1.500\n"), std::string::npos);
  EXPECT_NE(Read(second / "summary.csv").find(",1,0,4.000,4.000,4.000\n"), std::string::npos);
  EXPECT_THROW(bench.Export(first / "frames.csv", run), fs::filesystem_error);
}

TEST_F(DemoBenchmarkTest, LongDemosReportOmittedSamples) {
  bench.Start();
  for (int i = 0; i <= 65538; ++i)
    Frame(i * 1000);
  const auto dir = bench.Export(root, run);
  ASSERT_FALSE(dir.empty());
  EXPECT_NE(Read(dir / "summary.csv").find(",65536,2,1.000,1.000,1.000\n"), std::string::npos);
}
} // namespace
