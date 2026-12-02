#include "ReadingStats.h"

#include <cstdio>
#include <cstdlib>

namespace readstats {

// Howard Hinnant's civil-date algorithms (public domain).
int64_t daysFromCivil(int y, int m, int d) {
  y -= m <= 2;
  const int64_t era = (y >= 0 ? y : y - 399) / 400;
  const unsigned yoe = static_cast<unsigned>(y - era * 400);
  const unsigned doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + d - 1;
  const unsigned doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
  return era * 146097 + static_cast<int64_t>(doe) - 719468;
}

Date civilFromDays(int64_t z) {
  z += 719468;
  const int64_t era = (z >= 0 ? z : z - 146096) / 146097;
  const unsigned doe = static_cast<unsigned>(z - era * 146097);
  const unsigned yoe = (doe - doe / 1460 + doe / 36524 - doe / 146096) / 365;
  const int64_t y = static_cast<int64_t>(yoe) + era * 400;
  const unsigned doy = doe - (365 * yoe + yoe / 4 - yoe / 100);
  const unsigned mp = (5 * doy + 2) / 153;
  const unsigned d = doy - (153 * mp + 2) / 5 + 1;
  const unsigned m = mp < 10 ? mp + 3 : mp - 9;
  return Date{static_cast<int>(y + (m <= 2)), static_cast<int>(m), static_cast<int>(d)};
}

int daysInMonth(int y, int m) {
  static const int dm[] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  if (m == 2 && ((y % 4 == 0 && y % 100 != 0) || y % 400 == 0)) return 29;
  return dm[m - 1];
}

int weekday(int64_t dayNumber) {
  // 1970-01-01 was a Thursday (4).
  int64_t w = (dayNumber + 4) % 7;
  if (w < 0) w += 7;
  return static_cast<int>(w);
}

void Stats::addSeconds(int64_t dayNumber, const std::string& bookKey, uint32_t seconds) {
  if (seconds == 0 || bookKey.empty()) return;
  perDay[dayNumber][bookKey] += seconds;
}

uint64_t Stats::totalSeconds() const {
  uint64_t t = 0;
  for (const auto& d : perDay)
    for (const auto& b : d.second) t += b.second;
  return t;
}

uint64_t Stats::secondsForDay(int64_t dayNumber) const {
  auto it = perDay.find(dayNumber);
  if (it == perDay.end()) return 0;
  uint64_t t = 0;
  for (const auto& b : it->second) t += b.second;
  return t;
}

uint64_t Stats::secondsForBook(const std::string& bookKey) const {
  uint64_t t = 0;
  for (const auto& d : perDay) {
    auto it = d.second.find(bookKey);
    if (it != d.second.end()) t += it->second;
  }
  return t;
}

int Stats::currentStreak(int64_t today) const {
  int64_t day = today;
  if (secondsForDay(day) == 0) day--;  // streak is still alive if you haven't read yet today
  int n = 0;
  while (secondsForDay(day) > 0) {
    n++;
    day--;
  }
  return n;
}

int Stats::longestStreak() const {
  int best = 0, run = 0;
  int64_t prev = 0;
  bool first = true;
  for (const auto& d : perDay) {
    if (secondsForDay(d.first) == 0) continue;
    run = (!first && d.first == prev + 1) ? run + 1 : 1;
    if (run > best) best = run;
    prev = d.first;
    first = false;
  }
  return best;
}

uint8_t Stats::heatLevel(uint64_t seconds, uint32_t goalSeconds) {
  if (seconds == 0) return 0;
  if (goalSeconds == 0) return 4;
  if (seconds >= goalSeconds) return 4;
  // 1..3 across (0, goal)
  const uint64_t third = goalSeconds / 3;
  if (seconds < third) return 1;
  if (seconds < third * 2) return 2;
  return 3;
}

std::vector<uint8_t> Stats::monthHeat(int year, int month, uint32_t goalSeconds) const {
  const int n = daysInMonth(year, month);
  std::vector<uint8_t> out(n, 0);
  const int64_t first = daysFromCivil(year, month, 1);
  for (int i = 0; i < n; i++) out[i] = heatLevel(secondsForDay(first + i), goalSeconds);
  return out;
}

std::string Stats::serialize() const {
  std::string out;
  char buf[96];
  for (const auto& d : perDay) {
    for (const auto& b : d.second) {
      snprintf(buf, sizeof(buf), "%lld,", static_cast<long long>(d.first));
      out += buf;
      out += b.first;
      snprintf(buf, sizeof(buf), ",%u\n", static_cast<unsigned>(b.second));
      out += buf;
    }
  }
  return out;
}

int Stats::parse(const std::string& text) {
  int accepted = 0;
  size_t pos = 0;
  while (pos < text.size()) {
    size_t eol = text.find('\n', pos);
    if (eol == std::string::npos) eol = text.size();
    const std::string line = text.substr(pos, eol - pos);
    pos = eol + 1;
    const size_t c1 = line.find(',');
    const size_t c2 = line.rfind(',');
    if (c1 == std::string::npos || c1 == 0 || c2 == c1) continue;
    char* end = nullptr;
    const long long day = strtoll(line.c_str(), &end, 10);
    if (end != line.c_str() + c1) continue;
    const std::string key = line.substr(c1 + 1, c2 - c1 - 1);
    const unsigned long secs = strtoul(line.c_str() + c2 + 1, &end, 10);
    if (key.empty() || end == line.c_str() + c2 + 1) continue;
    addSeconds(day, key, static_cast<uint32_t>(secs));
    accepted++;
  }
  return accepted;
}

std::string formatDuration(uint64_t seconds) {
  const uint64_t mins = seconds / 60;
  char buf[48];
  if (mins >= 60) {
    snprintf(buf, sizeof(buf), "%llu h %llu min", static_cast<unsigned long long>(mins / 60),
             static_cast<unsigned long long>(mins % 60));
  } else {
    snprintf(buf, sizeof(buf), "%llu min", static_cast<unsigned long long>(mins));
  }
  return buf;
}

}  // namespace readstats
