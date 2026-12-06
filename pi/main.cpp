// The sign on a Raspberry Pi: runs the show and takes its settings from the phone page.
//   ledsign            run the show
//   ledsign --test     a square on every module, to check the wiring
//   ledsign --finder   the orientation finder (see the README): an F and 1-8 dots per module
// The phone page writes a small key=value file (brightness, paused, skip, message) at
// /var/lib/led-sign/settings, or wherever LEDSIGN_SETTINGS points; scores.py keeps today's
// football games, one per line, at /var/lib/led-sign/scores (or LEDSIGN_SCORES), and which
// show plays today at /var/lib/led-sign/today (or LEDSIGN_TODAY). Personal birthday roasts, kept
// only on the Pi, are at /var/lib/led-sign/roasts (or LEDSIGN_ROASTS), one "NAME: ROAST" a line.
#include <chrono>
#include <csignal>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <ctime>
#ifdef __linux__
#include <sys/timex.h>
#endif
#include <fstream>
#include <random>
#include <sstream>
#include <string>
#include <thread>

#include "config.h"
#include "matrix.h"
#include "show.h"
#include "today.h"

using Clock = std::chrono::steady_clock;
using std::chrono::milliseconds;

static const char *settingsPath = "/var/lib/led-sign/settings";
static const char *scoresPath = "/var/lib/led-sign/scores";
static const char *todayPath = "/var/lib/led-sign/today";
static const char *roastsPath = "/var/lib/led-sign/roasts";
static std::string lastSettings;  // file contents as last read, to spot changes
static Clock::time_point checkedAt;

static int brightness = BRIGHTNESS;
static bool paused;
static long skipCount = -1;  // the page bumps this to skip the current scene
static bool skipping;
static char message[161];
static bool messageNew;

// Lines are rewritten in place, so a game being scrolled never points at freed memory
static char scores[16][48];
static uint8_t scoreLines;

static void readScores() {
  std::ifstream in(scoresPath);
  uint8_t n = 0;
  for (std::string line; n < 16 && std::getline(in, line);)
    if (!line.empty()) std::snprintf(scores[n++], sizeof scores[0], "%s", line.c_str());
  scoreLines = n;
}

static void readSettings() {
  std::ifstream in(settingsPath);
  if (!in) return;
  std::stringstream all;
  all << in.rdbuf();
  if (all.str() == lastSettings) return;
  lastSettings = all.str();

  std::istringstream lines(lastSettings);
  for (std::string line; std::getline(lines, line);) {
    size_t eq = line.find('=');
    if (eq == std::string::npos) continue;
    std::string key = line.substr(0, eq), value = line.substr(eq + 1);
    if (key == "brightness") {
      int b = std::atoi(value.c_str());
      b = b < 0 ? 0 : b > 15 ? 15 : b;
      if (b != brightness) matrixBrightness(brightness = b);
    } else if (key == "paused") {
      paused = value == "1";
    } else if (key == "skip") {
      long n = std::atol(value.c_str());
      if (skipCount >= 0 && n != skipCount) skipping = true;
      skipCount = n;
    } else if (key == "message" && value != message) {
      std::snprintf(message, sizeof message, "%s", value.c_str());
      messageNew = message[0] != 0;
      if (messageNew) skipping = true;  // end the current scene so it shows up straight away
    }
  }
}

// Today's show and its words. Fields are rewritten in place, so text being drawn stays valid.
static Today todayNow;
static std::string lastToday;

static void readToday() {
  std::ifstream in(todayPath);
  if (!in) return;  // no file yet: keep playing what's playing
  std::stringstream all;
  all << in.rdbuf();
  const std::string text = all.str();
  if (text == lastToday) return;
  lastToday = text;
  Today next;
  parseToday(text.c_str(), &next);
  if (!next.show[0]) return;  // empty or garbled: keep playing what's playing
  if (resolveShow(next.show) != resolveShow(todayNow.show)) skipping = true;  // end the scene now
  std::memcpy(&todayNow, &next, sizeof next);
}

// The personal roasts. The text is rewritten in place, so a roast being drawn stays valid; a
// missing file means none.
static char roastsNow[8192];
static std::string lastRoasts;

static void readRoasts() {
  std::ifstream in(roastsPath);
  std::string text;
  if (in) {
    std::stringstream all;
    all << in.rdbuf();
    text = all.str();
  }
  if (text == lastRoasts) return;
  lastRoasts = text;
  const size_t n = std::min(text.size(), sizeof roastsNow - 1);
  std::memcpy(roastsNow, text.data(), n);
  roastsNow[n] = 0;
}

// systemd stops the sign with SIGTERM (shutting down, a restart, the battery running flat): the
// display goes dark rather than staying lit on its last frame
static volatile std::sig_atomic_t stopping;

static void stop(int) { stopping = 1; }

static void checkSettings() {
  if (stopping) {
    matrixOff();
    std::exit(0);
  }
  if (Clock::now() - checkedAt < milliseconds(300)) return;
  checkedAt = Clock::now();
  readSettings();
  readScores();
  readToday();
  readRoasts();
}

bool frame(uint16_t ms) {
  const Clock::time_point until = Clock::now() + milliseconds(ms);
  matrixShow(fb);
  for (Clock::time_point now; (now = Clock::now()) < until;) {
    checkSettings();
    if (paused) {
      static const uint8_t blank[WIDTH] = {0};
      matrixShow(blank);
      while (paused) {
        std::this_thread::sleep_for(milliseconds(200));
        checkSettings();
      }
      matrixShow(fb);
    }
    std::this_thread::sleep_for(std::min<Clock::duration>(milliseconds(10), until - now));
  }
  if (!skipping) return true;
  skipping = false;
  return false;
}

uint32_t rnd(uint32_t n) {
  static std::mt19937 gen{std::random_device{}()};
  return n ? gen() % n : 0;
}

const char *phoneMessage(bool *isNew) {
  *isNew = messageNew;
  messageNew = false;
  return message[0] ? message : nullptr;
}

uint8_t scoreCount() { return scoreLines; }

const char *scoreLine(uint8_t i) { return i < scoreLines ? scores[i] : nullptr; }

const char *today(const char *key) { return todayValue(todayNow, key); }

const char *personalRoasts() { return roastsNow; }

// True once the clock has been set from the internet since boot (what `timedatectl` calls
// NTPSynchronized). Until then, after an offline reboot, the time is only the last one saved
// and may be well behind, so there are no countdowns. Once synced it stays trusted.
static bool clockSynced() {
#ifdef __linux__
  static bool synced;
  if (!synced) {
    struct timex tx = {};
    synced = adjtimex(&tx) != TIME_ERROR && !(tx.status & STA_UNSYNC);
  }
  return synced;
#else
  return true;  // the terminal build on a Mac
#endif
}

bool localTime(LocalTime *t) {
  if (!clockSynced()) return false;
  const auto now = std::chrono::system_clock::now();
  const std::time_t secs = std::chrono::system_clock::to_time_t(now);
  std::tm tm;
  localtime_r(&secs, &tm);
  if (tm.tm_year + 1900 < 2025) return false;  // a clock that was never set
  const long ms = std::chrono::duration_cast<milliseconds>(now.time_since_epoch()).count() % 1000;
  t->year = tm.tm_year + 1900;
  t->month = tm.tm_mon + 1;
  t->day = tm.tm_mday;
  t->ms = ((tm.tm_hour * 60 + tm.tm_min) * 60 + tm.tm_sec) * 1000 + ms;
  return true;
}

int main(int argc, char **argv) {
  if (const char *path = std::getenv("LEDSIGN_SETTINGS")) settingsPath = path;
  if (const char *path = std::getenv("LEDSIGN_SCORES")) scoresPath = path;
  if (const char *path = std::getenv("LEDSIGN_TODAY")) todayPath = path;
  if (const char *path = std::getenv("LEDSIGN_ROASTS")) roastsPath = path;
  matrixBegin(ORIENTATION, brightness);
  readSettings();
  readScores();
  readToday();
  readRoasts();
  skipping = false;     // the first show starts from the top
  messageNew = false;  // a message left from before shows in turn, not straight away

  if (argc > 1 && std::strcmp(argv[1], "--finder") == 0) {
    static const uint8_t F[5] = {0x7F, 0x09, 0x09, 0x09, 0x01};
    for (;;) {
      for (uint8_t k = 0; k < 8; k++) {
        std::printf("%d dots = ORIENTATION %d (or %d if the cable enters at the right-hand end)\n",
                    k + 1, k * 2, k * 2 + 1);
        std::fflush(stdout);
        matrixOrientation(k * 2);
        for (uint8_t m = 0; m < MODULES; m++) {
          for (uint8_t c = 0; c < 8; c++) fb[m * 8 + c] = c < 5 ? F[c] : 0;
          fb[m * 8 + 6] = 0xFF >> (7 - k);  // k + 1 dots
        }
        matrixShow(fb);
        std::this_thread::sleep_for(milliseconds(4000));
      }
    }
  }
  if (argc > 1 && std::strcmp(argv[1], "--test") == 0) {
    for (int c = 0; c < WIDTH; c++) fb[c] = (c % 8 == 0 || c % 8 == 7) ? 0xFF : 0x81;
    for (;;) {
      matrixShow(fb);
      std::this_thread::sleep_for(milliseconds(1000));
    }
  }
  std::signal(SIGTERM, stop);
  std::signal(SIGINT, stop);
  for (;;) runShow();
}
