#include "../lib/ReadingStats/src/ReadingStats.h"
#include <cassert>
#include <cstdio>
using namespace readstats;
int main() {
  // date math round-trips and known anchors
  assert(daysFromCivil(1970,1,1)==0);
  assert(weekday(0)==4);                       // Thursday
  assert(weekday(daysFromCivil(2026,12,1))==2); // Tuesday
  Date d = civilFromDays(daysFromCivil(2024,2,29));
  assert(d.year==2024&&d.month==2&&d.day==29);
  assert(daysInMonth(2024,2)==29 && daysInMonth(2026,2)==28 && daysInMonth(1900,2)==28 && daysInMonth(2000,2)==29);
  for (int64_t i=-800;i<30000;i+=7){Date x=civilFromDays(i);assert(daysFromCivil(x.year,x.month,x.day)==i);}

  Stats s;
  int64_t t = daysFromCivil(2026,12,1);
  s.addSeconds(t,   "abc", 600);
  s.addSeconds(t,   "abc", 1500);   // same day/book merges -> 2100 (>= goal)
  s.addSeconds(t-1, "xyz", 900);
  s.addSeconds(t-2, "xyz", 60);
  s.addSeconds(t-5, "abc", 300);
  assert(s.totalSeconds()==2100+900+60+300);
  assert(s.secondsForBook("abc")==2400 && s.secondsForBook("xyz")==960);
  assert(s.currentStreak(t)==3);
  assert(s.currentStreak(t+1)==3);  // today empty, streak alive via yesterday
  assert(s.currentStreak(t+2)==0);
  assert(s.longestStreak()==3 && s.daysRead()==4);
  auto heat = s.monthHeat(2026,12);
  assert(heat.size()==31 && heat[0]==4);       // Dec 1 -> goal reached
  auto nov = s.monthHeat(2026,11);
  assert(nov[29]==2 && nov[28]==1 && nov[25]==1);
  // round trip + malformed lines
  Stats r; int n = r.parse(s.serialize() + "garbage\n1,,5\n,x,3\n9,k,notnum\n");
  assert(n==4 && r.totalSeconds()==s.totalSeconds());
  assert(formatDuration(8*3600+34*60)=="8 h 34 min" && formatDuration(30)=="0 min");
  puts("all tests passed");
}
