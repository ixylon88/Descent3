/*
 * Descent 3
 * Copyright (C) 2026 Descent Developers
 *
 * This program is free software: you can redistribute it and/or modify
 * it under the terms of the GNU General Public License as published by
 * the Free Software Foundation, either version 3 of the License, or
 * (at your option) any later version.
 *
 * This program is distributed in the hope that it will be useful,
 * but WITHOUT ANY WARRANTY; without even the implied warranty of
 * MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
 * GNU General Public License for more details.
 *
 * You should have received a copy of the GNU General Public License
 * along with this program.  If not, see <http://www.gnu.org/licenses/>.
 */

// Adapted from tophyr's rtperformance tests in DescentDevelopers/Descent3 #761 and #762.
#include <algorithm>
#include <cstring>
#include <filesystem>
#include <fstream>
#include <mutex>
#include <process.h>
#include <sstream>
#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "chrono_timer.h"
#include "manage.h"
#include "rtperformance.h"

// Supply the game's log directory without linking the asset manager.
char LocalD3Dir[TABLE_NAME_LEN]{};
extern INT64 Runtime_performance_flags;

namespace {

TEST(RtpFlags, DisableFlagsMacroClearsOnlyTheGivenFlags) {
  const auto saved = Runtime_performance_flags;
  rtp_EnableFlags(RTI_RENDERFRAMETIME | RTI_POLYSDRAWN);
  RTP_DISABLEFLAGS(RTI_POLYSDRAWN);
  EXPECT_EQ(Runtime_performance_flags & RTI_POLYSDRAWN, 0);
  EXPECT_NE(Runtime_performance_flags & RTI_RENDERFRAMETIME, 0);
  Runtime_performance_flags = saved;
}

std::vector<std::string> Split(const std::string &line) {
  std::istringstream input(line);
  std::vector<std::string> fields;
  for (std::string field; std::getline(input, field, ',');)
    fields.push_back(field);
  return fields;
}

class RtpLogTest : public testing::Test {
protected:
  void SetUp() override {
    static std::once_flag clock;
    std::call_once(clock, D3::ChronoTimer::Initialize);

    // CTest can run separate test processes concurrently.
    const auto dir = std::filesystem::temp_directory_path() / ("d3-rtp-" + std::to_string(_getpid()));
    const auto path = dir.string();
    ASSERT_LT(path.size(), sizeof(LocalD3Dir));
    ASSERT_TRUE(std::filesystem::create_directory(dir));
    std::strcpy(LocalD3Dir, path.c_str());

    // Use a known frequency instead of calling rtp_Init(), which queries the hardware clock.
    Runtime_performance_clockfreq = 1000;
    rtp_StartLog();
    RTP_RECORDVALUE(renderframe_time, 2500);
    RTP_RECORDVALUE(obj_do_frm, 100);
    RTP_RECORDVALUE(fvi_calls, 3);
    RTP_RECORDVALUE(fvi_time, 250);
    rtp_RecordFrame();
    rtp_StopLog();

    std::ifstream log(dir / "D3Performance.txt");
    std::string line;
    ASSERT_TRUE(std::getline(log, line));
    header = Split(line);
    ASSERT_TRUE(std::getline(log, line));
    row = Split(line);
  }

  void TearDown() override {
    Runtime_performance_enabled = 0;
    Runtime_performance_clockfreq = saved_frequency;
    if (LocalD3Dir[0]) {
      const std::filesystem::path dir(LocalD3Dir);
      LocalD3Dir[0] = '\0';
      std::filesystem::remove(dir / "D3Performance.txt");
      std::filesystem::remove(dir);
    }
  }

  double Column(const std::string &name) const {
    const auto it = std::find(header.begin(), header.end(), name);
    const auto index = static_cast<size_t>(it - header.begin());
    if (it == header.end() || index >= row.size()) {
      ADD_FAILURE() << "Missing column " << name;
      return 0;
    }
    return std::stod(row[index]);
  }

  const INT64 saved_frequency = Runtime_performance_clockfreq;
  std::vector<std::string> header, row;
};

TEST_F(RtpLogTest, DataRowsHaveOneFieldPerHeaderColumn) {
  EXPECT_EQ(header.size(), 36u);
  EXPECT_EQ(row.size(), header.size());
  EXPECT_NEAR(Column("ObjDoFrame"), 0.1, 1e-6);
  EXPECT_EQ(Column("NumFVICalls"), 3);
}

TEST_F(RtpLogTest, FviTimeIsReportedInSeconds) {
  EXPECT_NEAR(Column("FVITime"), 0.25, 1e-6);
}

TEST_F(RtpLogTest, RenderTimeStillUsesSeconds) {
  EXPECT_NEAR(Column("RenderFrameTime"), 2.5, 1e-6);
}

} // namespace
