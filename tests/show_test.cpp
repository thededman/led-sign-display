// Tests for the show table and the today file reader, with a scripted platform.
//   tests/run.sh
#include <cassert>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <fstream>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#include "effects.h"
#include "show.h"
#include "shows/birthday.h"
#include "today.h"

static int frames, switchAt = -1;
static const char *todayShow = "thanksgiving", *switchTo = "";

// A scripted clock: off until setClock(), then moved on by every frame
static bool haveClock;
static uint16_t clockYear;
static uint8_t clockMonth, clockDay;
static uint64_t clockMs;  // since midnight; can run past it until localTime() is asked

static void setClock(uint16_t y, uint8_t mo, uint8_t d, uint8_t h, uint8_t mi, uint8_t sec) {
  haveClock = true;
  clockYear = y;
  clockMonth = mo;
  clockDay = d;
  clockMs = ((h * 60 + mi) * 60 + sec) * 1000ull;
}

static uint8_t monthDays(uint16_t y, uint8_t m) {
  static const uint8_t DAYS[12] = {31, 28, 31, 30, 31, 30, 31, 31, 30, 31, 30, 31};
  const bool leap = (y % 4 == 0 && y % 100 != 0) || y % 400 == 0;
  return m == 2 && leap ? 29 : DAYS[m - 1];
}

bool localTime(LocalTime *t) {
  if (!haveClock) return false;
  for (; clockMs >= 86400000ull; clockMs -= 86400000ull) {
    if (++clockDay > monthDays(clockYear, clockMonth)) {
      clockDay = 1;
      if (++clockMonth > 12) {
        clockMonth = 1;
        clockYear++;
      }
    }
  }
  *t = {clockYear, clockMonth, clockDay, (uint32_t)clockMs};
  return true;
}

// What was on the sign at chosen moments: ms after setClock()
static uint64_t elapsed;
static uint64_t shotAt[3];
static uint8_t shots[3][WIDTH];
static bool shotTaken[3];

static uint64_t switchAtMs = UINT64_MAX;  // or switch shows when the clock gets this far
static uint8_t testScores;                 // how many score lines the scores screen has

bool frame(uint16_t ms) {
  frames++;
  if (switchAtMs >= elapsed && switchAtMs < elapsed + ms) {  // the today file changes mid-frame
    todayShow = switchTo;
    elapsed += ms;
    clockMs += ms;
    return false;
  }
  for (int i = 0; i < 3; i++)
    if (!shotTaken[i] && shotAt[i] >= elapsed && shotAt[i] < elapsed + ms) {
      std::memcpy(shots[i], fb, WIDTH);
      shotTaken[i] = true;
    }
  elapsed += ms;
  clockMs += ms;
  if (frames == switchAt) {  // the today file changes: the platform ends the scene
    todayShow = switchTo;
    return false;
  }
  assert(frames < 200000);  // a pass that never ends
  return true;
}
uint32_t rnd(uint32_t n) {
  static uint32_t s = 1031;
  s = s * 1103515245u + 12345u;
  return n ? (s >> 8) % n : 0;
}
static const char *testPhone;  // the phone page's message, or nullptr
const char *phoneMessage(bool *isNew) {
  *isNew = false;
  return testPhone;
}
static const char *testRoasts = "";  // the Pi's roasts file
const char *personalRoasts() { return testRoasts; }
static const char *const SCORE_LINES[16] = {
  "*DET 24 @ DAL 21 Q4 2:10", "NYJ 17 @ LAC 3 FINAL", "MIN @ SF 8:20 PM", "BUF 17 @ KC 21 Q3 4:32",
  "NYG 10 @ DAL 24 FINAL", "MIA @ NE 1:00 PM", "BOS 101 @ NY 99 Q4 0:40", "CHI 3 @ TOR 2 P3 1:15",
  "LAL @ GS 10:30 PM", "SEA 20 @ ARI 17 OT 2:00", "DEN 9 @ LV 6 FINAL", "PIT @ CLE 4:25 PM",
  "TB 14 @ NO 14 HALFTIME", "HOU 7 @ IND 10 END Q1", "CAR @ ATL 1:00 PM", "WSH 21 @ PHI 28 FINAL"};
static int scoreCalls;  // how many scores screens were asked for
uint8_t scoreCount() {
  scoreCalls++;
  return testScores;
}
const char *scoreLine(uint8_t i) { return i < testScores ? SCORE_LINES[i] : nullptr; }
static const char *todayNames = "", *todayTurning = "", *todayPeople = "";
const char *today(const char *key) {
  if (std::strcmp(key, "show") == 0) return todayShow;
  if (std::strcmp(key, "names") == 0) return todayNames;
  if (std::strcmp(key, "turning") == 0) return todayTurning;
  if (std::strcmp(key, "people") == 0) return todayPeople;
  return "";
}

// The birthday people change (a new day): the roasts start over for them
static void newPeople(const char *people) {
  todayPeople = "";
  nextRoast();
  todayPeople = people;
}

static bool has(const std::string &s, const char *part) { return s.find(part) != std::string::npos; }

// Only letters the sign can show, and never "HE", "SHE", "HIS", "HER" or "HIM" as a word
static bool signText(const std::string &s) {
  for (char c : s)
    if (!std::strchr("ABCDEFGHIJKLMNOPQRSTUVWXYZ0123456789 !?.,'-&:/()", c)) return false;
  std::stringstream words(s);
  for (std::string w; words >> w;) {
    while (!w.empty() && !std::isalpha((unsigned char)w.back())) w.pop_back();
    for (const char *bad : {"HE", "SHE", "HIS", "HER", "HIM", "HERS"})
      if (w == bad) return false;
  }
  return true;
}

static std::string readFile(const char *path) {
  std::ifstream in(path);
  std::stringstream all;
  all << in.rdbuf();
  return all.str();
}

int main() {
  // which show a name means
  assert(std::strcmp(resolveShow("thanksgiving")->name, "thanksgiving") == 0);
  assert(std::strcmp(resolveShow("valentines")->name, "thanksgiving") == 0);  // not built yet
  assert(std::strcmp(resolveShow("")->name, "thanksgiving") == 0);

  // a show the sign doesn't have plays the fallback in full, instead of ending every pass
  todayShow = "valentines";
  frames = 0;
  runShow();
  assert(frames > 1000);

  // the birthday show is there too
  assert(std::strcmp(resolveShow("birthday")->name, "birthday") == 0);

  // a change of show mid-pass ends the pass early
  todayShow = "thanksgiving";
  switchAt = -1;
  frames = 0;
  runShow();
  const int fullPass = frames;
  todayShow = "thanksgiving";
  switchAt = 300;
  switchTo = "birthday";
  frames = 0;
  runShow();
  assert(frames < fullPass / 2);
  switchAt = -1;

  // the birthday show plays a full pass with names, and without any
  todayShow = "birthday";
  frames = 0;
  runShow();
  assert(frames > 1000);

  // the Christmas show: a full pass, with a clock (sleeps to go) and without
  assert(std::strcmp(resolveShow("christmas")->name, "christmas") == 0);
  todayShow = "christmas";
  setClock(2026, 12, 20, 18, 0, 0);
  frames = 0;
  runShow();
  assert(frames > 1000);
  haveClock = false;
  frames = 0;
  runShow();
  assert(frames > 1000);

  // the New Year show: a full pass, with a clock (the year rolls over) and without
  assert(std::strcmp(resolveShow("newyear")->name, "newyear") == 0);
  todayShow = "newyear";
  setClock(2026, 12, 28, 20, 0, 0);
  frames = 0;
  runShow();
  assert(frames > 1000);
  haveClock = false;
  frames = 0;
  runShow();
  assert(frames > 1000);

  // the date helpers
  setClock(2026, 12, 20, 9, 0, 0);
  assert(daysUntil(12, 25) == 5);
  setClock(2026, 12, 25, 9, 0, 0);
  assert(daysUntil(12, 25) == 0);
  setClock(2026, 12, 26, 9, 0, 0);
  assert(daysUntil(12, 25) == 364);
  setClock(2026, 12, 31, 23, 59, 50);
  assert(msToNewYear() == 10000 && newYearNumber() == 2027);
  setClock(2026, 12, 30, 12, 0, 0);
  assert(msToNewYear() == -1);
  setClock(2027, 1, 1, 0, 0, 1);
  assert(msToNewYear() == -1 && newYearNumber() == 2027);
  setClock(2028, 2, 28, 23, 0, 0);  // a leap year: the 29th comes next
  assert(daysUntil(3, 1) == 2);
  haveClock = false;
  assert(daysUntil(12, 25) == -1 && msToNewYear() == -1 && newYearNumber() == 0);

  // New Year's Eve: the countdown runs on time, inside whatever show is playing, even when a
  // long scene or a busy scores screen is running as its window opens
  for (uint8_t run = 0; run < 2; run++) {
    testScores = run ? 16 : 0;
    const uint8_t startSec = run ? 13 : 0;  // 23:55:00, then 23:55:13 with scores
    setClock(2026, 12, 31, 23, 55, startSec);
    elapsed = 0;
    const uint64_t toMidnight = 300000 - startSec * 1000;
    const uint64_t moments[3] = {toMidnight - 9500, toMidnight - 500, toMidnight + 500};
    for (int i = 0; i < 3; i++) {
      shotAt[i] = moments[i];  // 23:59:50.5, 23:59:59.5, 00:00:00.5
      shotTaken[i] = false;
    }
    todayShow = "thanksgiving";
    for (int pass = 0; pass < 6 && !shotTaken[2]; pass++) runShow();
    assert(shotTaken[0] && shotTaken[1] && shotTaken[2]);
    uint8_t ten[WIDTH] = {0}, one[WIDTH] = {0};
    drawText(ten, "10", centered("10", 2), 0, 2);
    drawText(one, "1", centered("1", 2), 0, 2);
    assert(std::memcmp(shots[0], ten, WIDTH) == 0);
    assert(std::memcmp(shots[1], one, WIDTH) == 0);
    assert(std::memcmp(shots[2], one, WIDTH) != 0);  // midnight: not still on 1
  }
  testScores = 0;

  // a show change at midnight (a Jan 1 birthday) doesn't cut the celebration short
  setClock(2026, 12, 31, 23, 59, 55);
  elapsed = 0;
  switchTo = "birthday";
  switchAtMs = 5500;  // 00:00:00.5
  todayShow = "newyear";
  newYearCountdown();
  assert(elapsed >= 5000 + 12000);  // HAPPY NEW YEAR! ran its course after the switch
  switchAtMs = UINT64_MAX;
  haveClock = false;

  // the today file, as the Python writer writes it
  Today t;
  const std::string sample = readFile("tests/today.sample");
  parseToday(sample.c_str(), &t);
  assert(!std::strcmp(t.show, "birthday") && !std::strcmp(t.why, "auto"));
  assert(!std::strcmp(t.names, "ALEX & ROBIN") && !std::strcmp(t.turning, "ROBIN TURNS 60!"));
  assert(!std::strcmp(todayValue(t, "names"), "ALEX & ROBIN") && !std::strcmp(todayValue(t, "nope"), ""));
  assert(!std::strcmp(t.people, "ALEX:|ROBIN:60") && !std::strcmp(todayValue(t, "people"), "ALEX:|ROBIN:60"));

  // garbage: lines without '=', an empty key, a key with no value, a 200-letter name
  const std::string junk = "garbage\n=\nshow\nnames=" + std::string(200, 'A') + "\n";
  parseToday(junk.c_str(), &t);
  assert(t.show[0] == 0 && std::strlen(t.names) == sizeof t.names - 1);

  // on a birthday the scores come after every third screen: 15 screens a pass, 5 scores screens,
  // pass after pass
  testScores = 16;
  todayShow = "birthday";
  todayNames = "ALEX & ROBIN";
  todayTurning = "ALEX TURNS 21! ROBIN TURNS 26!";
  todayPeople = "ALEX:21|ROBIN:26";
  for (int pass = 0; pass < 3; pass++) {
    scoreCalls = 0;
    runShow();
    assert(scoreCalls == 5);
  }
  todayNames = todayTurning = "";
  // the other shows still have the scores after every screen
  todayShow = "thanksgiving";
  scoreCalls = 0;
  runShow();
  assert(scoreCalls == 8);  // its 8 screens, each followed by the scores
  testScores = 0;

  // roasts: they take turns between the birthday people, with names and ages filled in, only
  // in the sign's letters, and no general roast repeats until all of a person's have shown
  todayShow = "birthday";
  newPeople("ALEX:21|ROBIN:26");
  std::vector<std::string> alex;
  for (int i = 0; i < 40; i++) {
    const std::string r = nextRoast();
    assert(has(r, i % 2 ? "ROBIN" : "ALEX"));
    assert(!has(r, "{") && signText(r));
    if (i % 2 == 0 && alex.size() < 20) alex.push_back(r);
  }
  assert(std::set<std::string>(alex.begin(), alex.end()).size() == 20);

  // personal roasts from the Pi's file: every other turn, matched by name whatever the case or
  // spaces, CRLF or not; other people's and lines without a colon are left out
  testRoasts = "ALEX: ALEX NAPS PRO\r\nrobin :ROBIN CAN'T PARK\nSAM: NOT TODAY\nNO COLON\n";
  newPeople("ALEX:21|ROBIN:26");
  std::vector<std::string> mixed;
  for (int i = 0; i < 24; i++) mixed.push_back(nextRoast());
  assert(mixed[0] == "ALEX NAPS PRO" && mixed[1] == "ROBIN CAN'T PARK");
  assert(mixed[2] != "ALEX NAPS PRO" && mixed[3] != "ROBIN CAN'T PARK");
  assert(mixed[4] == "ALEX NAPS PRO" && mixed[5] == "ROBIN CAN'T PARK");
  for (const std::string &r : mixed) assert(!has(r, "NOT TODAY") && !has(r, "NO COLON"));

  // no birth year: no roast that needs the age; a name with a colon in it
  testRoasts = "";
  newPeople("SAM:");
  for (int i = 0; i < 40; i++) {
    const std::string r = nextRoast();
    assert(has(r, "SAM") && !has(r, "{"));
  }
  newPeople("MR: X:30");
  assert(has(nextRoast(), "MR: X"));

  // a personal roast too long for the sign's buffer is cut, not overflowed
  const std::string longOne = "SAM: " + std::string(300, 'X') + "\n";
  testRoasts = longOne.c_str();
  newPeople("SAM:30");
  assert(std::strlen(nextRoast()) == 199);
  testRoasts = "";

  // a message from the phone takes every third roast slot
  testPhone = "HI";
  newPeople("ALEX:21|ROBIN:26");
  for (int i = 1; i <= 9; i++) assert((nextRoast() == std::string("HI")) == (i % 3 == 0));
  testPhone = nullptr;

  // the birthday people change while the show plays: the next roast is about the new ones
  nextRoast();
  todayPeople = "SAM:30";
  assert(has(nextRoast(), "SAM"));

  // nobody's birthday today (picked by hand, or an old today file): the jokes, all different
  todayPeople = "";
  std::set<std::string> jokes;
  for (int i = 0; i < 18; i++) jokes.insert(nextRoast());
  assert(jokes.size() == 18 && jokes.count("MORE CANDLES, MORE WISHES!"));
  todayShow = "thanksgiving";

  std::puts("show tests: OK");
  return 0;
}
