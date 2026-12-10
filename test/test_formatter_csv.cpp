/**
 * @author popmonkey+jres@gmail.com
 * @file test/test_formatter_csv.cpp
 * @brief Tests for CSV output formatting.
 */

#include "gtest/gtest.h"
#include "formatter/formatter_core.hpp"
#include "nlohmann/json.hpp"
#include <fstream>
#include <string>

using json = nlohmann::json;

TEST(FormatterCSVTest, ScheduleGeneration) {
    // Create Mock Data
    std::vector<json> schedule;
    schedule.push_back({
        {"id", 1},
        {"startTime", "2023-01-01T12:00:00Z"},
        {"endTime", "2023-01-01T13:00:00Z"},
        {"driver", "DriverA"},
        {"spotter", "SpotterB"}
    });

    // Run Function
    std::string result = jres::generate_schedule_csv_string(schedule, true);

    // Assertions
    EXPECT_NE(result.find("Stint,Start Time (UTC),End Time (UTC)"), std::string::npos) << "Header is incorrect";
    EXPECT_NE(result.find("Assigned Spotter"), std::string::npos) << "Spotter column missing";
    EXPECT_EQ(result.find("Laps"), std::string::npos) << "Laps column should not exist";
    
    EXPECT_NE(result.find("1,2023-01-01T12:00:00Z,2023-01-01T13:00:00Z,DriverA,SpotterB"), std::string::npos) << "CSV data row is incorrect";
}

TEST(FormatterCSVTest, EscapesSpecialCharacters) {
    std::vector<json> schedule;
    schedule.push_back({
        {"id", 1},
        {"startTime", "2023-01-01T12:00:00Z"},
        {"endTime", "2023-01-01T13:00:00Z"},
        {"driver", "Doe, \"Fast\" John"},
        {"spotter", "Spotter, B"}
    });

    std::string result = jres::generate_schedule_csv_string(schedule, true);
    EXPECT_NE(result.find("\"Doe, \"\"Fast\"\" John\",\"Spotter, B\""), std::string::npos)
        << "Expected RFC 4180 escaped CSV fields, got: " << result;
}

TEST(FormatterCSVTest, HasSpottersFalseWhenNoneOrAllNA) {
    json solved = {
        {"options", {{"spotterMode", "none"}}},
        {"teamMembers", {{{"name", "DriverA"}, {"isDriver", 1}, {"isSpotter", 0}, {"tzOffset", 0}}}},
        {"schedule", {{
            {"id", 1},
            {"startTime", "2023-01-01T12:00:00Z"},
            {"endTime", "2023-01-01T13:00:00Z"},
            {"driver", "DriverA"},
            {"spotter", "N/A"}
        }}}
    };

    const std::string outPath = "/tmp/jres_test_no_spotters.csv";
    jres::write_output(solved, outPath, "csv");

    std::ifstream f(outPath);
    ASSERT_TRUE(f.is_open());
    std::string content((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
    EXPECT_EQ(content.find("Assigned Spotter"), std::string::npos)
        << "Spotter column should be omitted when spotterMode is 'none'";
}

TEST(FormatterCSVTest, WriteToInvalidPathThrows) {
    json solved = {
        {"teamMembers", {{{"name", "DriverA"}, {"isDriver", 1}, {"isSpotter", 0}, {"tzOffset", 0}}}},
        {"schedule", {{
            {"id", 1},
            {"startTime", "2023-01-01T12:00:00Z"},
            {"endTime", "2023-01-01T13:00:00Z"},
            {"driver", "DriverA"},
            {"spotter", "N/A"}
        }}}
    };

    EXPECT_THROW(jres::write_output(solved, "/nonexistent_jres_dir/out.csv", "csv"), std::runtime_error);
    EXPECT_THROW(jres::write_output(solved, "/nonexistent_jres_dir/out.txt", "txt"), std::runtime_error);
    EXPECT_THROW(jres::write_output(solved, "/nonexistent_jres_dir/out.zip", "zip"), std::runtime_error);
}

TEST(FormatterCSVTest, SanitizeZipFilename) {
    EXPECT_EQ(jres::sanitize_zip_filename("John Doe"), "John_Doe");
    EXPECT_EQ(jres::sanitize_zip_filename("../../etc/passwd"), "etc_passwd");
    EXPECT_EQ(jres::sanitize_zip_filename("a\\b:c*d?e"), "a_b_c_d_e");
    EXPECT_EQ(jres::sanitize_zip_filename("...///"), "member");
    EXPECT_EQ(jres::sanitize_zip_filename("Driver-1_Fast"), "Driver-1_Fast");
}
