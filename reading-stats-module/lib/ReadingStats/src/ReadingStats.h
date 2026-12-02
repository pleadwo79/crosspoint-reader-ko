#pragma once
// Reading statistics core: per-day, per-book reading seconds.
// No Arduino/SdFat dependencies. Persistence is text so the glue layer can
// read/write it with whatever file API the firmware uses.
//
// File format (one record per line):  <dayNumber>,<bookKey>,<seconds>
//   dayNumber = days since 1970-01-01 (UTC/local, whatever the clock provides)
//   bookKey   = book cache hash (no commas/newlines)
#include <cstdint>
#include <map>
#include <string>
#include <vector>

namespace readstats {

struct Date {
  int year;
  int month;  // 1-12
  int day;    // 1-31
};

Date civilFromDays(int64_t z);                  // days since epoch -> y/m/d
int64_t daysFromCivil(int y, int m, int d);     // y/m/d -> days since epoch
int daysInMonth(int y, int m);
int weekday(int64_t dayNumber);                 // 0=Sunday .. 6=Saturday

class Stats {
 public:
  void addSeconds(int64_t dayNumber, const std::string& bookKey, uint32_t seconds);

  uint64_t totalSeconds() const;
  uint64_t secondsForDay(int64_t dayNumber) const;
  uint64_t secondsForBook(const std::string& bookKey) const;
  // Number of consecutive days with reading, ending at today (or yesterday if today is empty).
  int currentStreak(int64_t today) const;
  int longestStreak() const;
  int daysRead() const { return static_cast<int>(perDay.size()); }

  // Heat-map level 0..4 for each day of the month (index 0 = day 1).
  // Levels are relative to `goalSeconds` (default 30 min = level 4 at >= goal).
  std::vector<uint8_t> monthHeat(int year, int month, uint32_t goalSeconds = 1800) const;
  static uint8_t heatLevel(uint64_t seconds, uint32_t goalSeconds);

  std::string serialize() const;
  // Merges parsed lines into this object. Malformed lines are skipped. Returns lines accepted.
  int parse(const std::string& text);

 private:
  std::map<int64_t, std::map<std::string, uint32_t>> perDay;
};

std::string formatDuration(uint64_t seconds);  // "8 h 34 min", "12 min", "0 min"

}  // namespace readstats
