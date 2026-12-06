# Birthday Roasts Implementation Plan

> **For agentic workers:** REQUIRED SUB-SKILL: Use superpowers:subagent-driven-development (recommended) or superpowers:executing-plans to implement this plan task-by-task. Steps use checkbox (`- [ ]`) syntax for tracking.

**Goal:** On a birthday, the sign roasts each birthday person all day, with general roasts from the repo and personal ones from a file kept only on the Pi, and the football scores after every third screen.

**Architecture:**
- `pi/season.py` adds a `people` value (each birthday person's name and age) to the today file.
- The birthday show picks each roast slot's text in `nextRoast()`:
  - general roasts from `birthday_words.h`, with `{NAME}` and `{AGE}` filled in;
  - personal roasts from a new platform hook, `personalRoasts()`, which returns the Pi's roasts file.
- The birthday pass uses a new `playThenScoresEvery(3, scene)` helper, so the scores come after every third screen.

**Tech Stack:** C++17 for the show code, the Pi and the preview; Python 3 for the scores service and web server; `tests/run.sh`.

**Spec:** `docs/superpowers/specs/2026-12-06-birthday-roasts-design.md` (issue #20)

## Global Constraints

- **No real names or personal details anywhere in the repo:** code, tests, samples, docs, commit messages, PR text. Made-up names only: ALEX, ROBIN, SAM.
- **Sign letters only in roast text:** `A-Z 0-9`, space and `! ? . , ' - & : / ( )`. The general roast templates may also contain `{NAME}` and `{AGE}`.
- **General roasts:**
  - Good-natured, nothing the neighbors would mind.
  - Never "HE", "SHE", "HIS" or "HER": use the name and "YOU".
  - About 12 for any age, 10 for age 21 and 10 for age 26.
- **The other shows don't change:** Thanksgiving, Christmas and New Year previews must stay byte-identical. Check with shasum before and after.
- **The birthday show stays Pi-only:** the `#error` on the UNO remains.
- **Release 1.6.0.** CHANGELOG entry, TIMELOG line.
- **Commits:** end with `(#20)` and the Co-Authored-By line.

## Review Focus

1. **A person with no birth year** (`SAM:`) or a name containing `:`: no roast that needs `{AGE}` is shown for them, and no `{` ever reaches the sign. *(Task 2 test)*
2. **The roasts file is missing, empty, uses CRLF, has lines without `:`, lowercase names, extra spaces, or a line over 200 letters:** there's no crash and no overflow, and matching personal roasts still show, cut to fit. *(Task 2 test)*
3. **The birthday people change while the show plays** (midnight, or the list is edited): the next roast is about the new people, never about yesterday's. *(Task 2 test)*
4. **A phone message is set during a birthday:** it takes every third roast slot. It's never lost and never takes every slot. *(Task 2 test)*
5. **An old today file without `people`** (the sign program updated before the scores service has rewritten the file): the roast slots play the old jokes. *(Task 2 test)*

---

### Task 1: `people` in the today file

**Files:**
- Modify: `pi/season.py` (`decide`, `today_text`)
- Modify: `src/today.h`, `src/today.cpp` (new field `people`)
- Modify: `tests/today.sample`, `tests/test_season.py`, `tests/test_scores_today.py` (wherever exact today text or dicts are expected), `tests/show_test.cpp` (the today.sample assertions)
- Modify: `tools/preview/samples/birthday.today`

**Interfaces:**
- Produces:
  - `decide(...)` returns a dict with the new key `"people"`.
  - The value is `"NAME:AGE|NAME:AGE"`, with each person's age after the *last* `:`.
  - The age is empty when no birth year was given (`"ALEX:|ROBIN:60"`).
  - The value is filled only when today is the birthday. When the birthday show is picked on another day, it's `""`.
  - `today_text` writes `people=` after `turning=`.
  - `struct Today` gains `char people[96]`, which `parseToday` and `todayValue(t, "people")` read.

- [ ] **Step 1: Write the failing tests**
  - Python, in `test_season.py`:
    - `test_people_on_the_birthday`: ALEX (no year) and ROBIN (year 1966) on 2026-07-04 give `"ALEX:|ROBIN:60"`.
    - `test_no_people_when_picked_on_another_day`: picked `birthday` on a day with no birthday gives `people == ""`, while `names` is still the next birthday's names.
    - `test_no_people_on_other_shows`.
  - `tests/today.sample` gains `people=ALEX:|ROBIN:60`.
  - `show_test.cpp` asserts `!strcmp(t.people, "ALEX:|ROBIN:60")` and `!strcmp(todayValue(t, "people"), "ALEX:|ROBIN:60")`.
- [ ] **Step 2: Run `tests/run.sh`.** Expected: the new tests FAIL, and so do existing tests that compare whole dicts or files, because of the new key.
- [ ] **Step 3: Implement.** Add the key to `decide`, `today_text`'s keys, `Today`, the `parseToday` fields table and `todayValue`. Update the expectations that compare whole outputs.
- [ ] **Step 4: Run `tests/run.sh`.** Expected: all pass.
- [ ] **Step 5: Commit** with the message "Today file: each birthday person's name and age (#20)".

### Task 2: The roasts

**Files:**
- Create: `src/shows/birthday.h` (declares `nextRoast()` for the tests)
- Modify: `src/show.h` (new hook), `src/shows/birthday.cpp`, `src/shows/birthday_words.h`
- Modify: `pi/main.cpp` (the roasts file, `LEDSIGN_ROASTS`), `tools/preview/preview.cpp` (`PREVIEW_ROASTS`), `tests/show_test.cpp` (scripted values)
- Create: `tools/preview/samples/roasts` (made-up names)

**Interfaces:**
- Consumes: `today("people")` from Task 1.
- Produces:
  - **`show.h`:** `const char *personalRoasts();` returns the Pi's roasts file text, or `""`. The text may change between frames; the pointer stays valid.
  - **Pi:** the file is `/var/lib/led-sign/roasts`, or `LEDSIGN_ROASTS`. It's read at start and in `checkSettings()`, keeping the last text the way `readToday` does.
  - **Preview:** `PREVIEW_ROASTS` names the file. An unreadable file prints a warning, like `PREVIEW_TODAY` does.
  - **`birthday.h`:** `const char *nextRoast();` returns the text for the next roast slot and moves the order on. The text stays valid until the next call.
  - **`birthday_words.h`:** `ROASTS_ANY[]`, `ROASTS_21[]` and `ROASTS_26[]`, PROGMEM like the jokes, plus `struct AgeRoasts { uint8_t age; const char *const *lines; uint8_t count; }` and `ROASTS_BY_AGE[]`.
  - The roasts file format is one `NAME: ROAST` per line. A line belongs to a person when it starts with their name, ignoring case and spaces, followed by `:`.

**`nextRoast()` rules** (from the spec):
- **No `people` today:** each slot gives the next of the old `JOKES`, and a set phone message takes every other slot, exactly as `sceneJoke` does now.
- **Otherwise:**
  - Every third slot is the phone message, if one is set. The others go to the people in turn: first, second, …, then back to the first.
  - On a person's turns, the 1st, 3rd, 5th and so on are their next personal roast, cycling, if they have any. All their other turns are general roasts.
  - Each person's general roasts are their age's set plus `ROASTS_ANY`, in a shuffled order (`rnd`), with no repeats until all have shown, then shuffled again.
  - Templates with `{AGE}` are left out for a person with no age.
  - Text is cut to fit a 200-letter buffer.
  - When `today("people")` changes, every person's place in the order starts over.
- **People:** up to 4. Each name is cut to 12 letters.

- [ ] **Step 1: Write the failing tests** in `show_test.cpp`. The harness's `today()` returns scripted `names`, `turning` and `people`; `personalRoasts()` and `phoneMessage()` return scripted text.
  - `people="ALEX:21|ROBIN:26"` with no roasts file: the first 40 roasts alternate between containing "ALEX" and containing "ROBIN".
    - None contains `{`.
    - Every character is a sign letter.
    - ALEX's first 20 roasts are all different.
  - The roasts file `"ALEX: ALEX NAPS PRO\r\nrobin :ROBIN CAN'T PARK\nSAM: NOT TODAY\nNO COLON\n"`:
    - ALEX's 1st and 3rd roasts are "ALEX NAPS PRO", and their 2nd isn't.
    - ROBIN's 1st is "ROBIN CAN'T PARK".
    - Nothing ever says "NOT TODAY".
  - `people="SAM:"`: 40 roasts, none containing `{` or "AGE".
  - A personal roast 300 letters long comes back as 199 letters.
  - With the phone message "HI": slots 3, 6 and 9 are "HI", and the rest aren't.
  - `people` changes to `"SAM:30"`: the very next roast contains "SAM".
  - `people=""`: the first roast is "MORE CANDLES, MORE WISHES!".
- [ ] **Step 2: Run `tests/run.sh`.** Expected: FAIL to link, since there's no `nextRoast` or `personalRoasts` yet.
- [ ] **Step 3: Implement**
  - The hook on the Pi, the preview and the harness. The UNO needs nothing: the birthday show isn't built there.
  - `nextRoast()`, and the roast lines themselves, within the Global Constraints.
  - `tools/preview/samples/roasts` with two made-up lines.
  - `sceneRoast()`: `parade(nextRoast(), 1 + rnd(4))`.
- [ ] **Step 4: Run `tests/run.sh`.** Expected: all pass.
- [ ] **Step 5: Commit** with the message "Birthday roasts: general ones by age, personal ones from the Pi (#20)".

### Task 3: A roasting pass with scores every third screen

**Files:**
- Modify: `src/effects.h`, `src/effects.cpp` (new helper), `src/shows/birthday.cpp` (`runBirthday`), `tests/show_test.cpp`

**Interfaces:**
- Consumes: `sceneRoast()` from Task 2.
- Produces: `void playThenScoresEvery(uint8_t n, void (*scene)())`. It plays the scene, then the scores after every nth screen played this way. Its count carries over between calls and passes.

**The birthday pass:**
- HAPPY BIRTHDAY, then the names (if any), then the turning text (if any).
- Then roast, roast, cake, roast, roast, interlude, roast, roast, interlude, roast, roast, finale.
- Every screen goes through `playThenScoresEvery(3, …)`.

- [ ] **Step 1: Write the failing tests.** The harness counts `scoreCount()` calls; `testScores = 16`.
  - With names, turning and people set, each of three birthday passes in a row calls the scores exactly 5 times (15 screens).
  - A Thanksgiving pass still calls them once per screen, so its count equals its screen count, the same as before this change. Record the number from a run before the change.
- [ ] **Step 2: Run `tests/run.sh`.** Expected: the birthday count FAILS. It's 9 per pass before the change.
- [ ] **Step 3: Implement** the helper and the new `runBirthday`.
- [ ] **Step 4: Run `tests/run.sh`.** Expected: all pass. Thanksgiving, Christmas and New Year previews match their shasums from before the change.
- [ ] **Step 5: Commit** with the message "Birthday pass: roasts all day, scores every third screen (#20)".

### Task 4: Keep the roasts across deploys; docs and release

**Files:**
- Modify: `pi/deploy.sh`, `README.md`, `CHANGELOG.md`, `TIMELOG.md`, `.claude/launch.json` if the preview config lists env vars
- Regenerate: `docs/images/` birthday stills, if the README shows a roast

**Interfaces:**
- **`deploy.sh`:**
  - Backs up `/var/lib/led-sign/roasts` to `~/.led-sign/roasts`, and puts it back when the Pi has none, with the same exit-code rules as the birthdays.
  - Loops over `birthdays roasts` rather than copying the block.

- [ ] **Step 1: Run `sh -n pi/deploy.sh`.** Then run the deploy's backup section against a stub `ssh` on PATH that runs commands locally on a temp directory, checking three cases: the file present, absent (exit 1), and the host unreachable (exit 255). Expected: present → backed up; absent with a backup → put back; unreachable → "Can't reach", exit 1.
- [ ] **Step 2: Docs.**
  - **README:** how roasts work. General ones are edited in `birthday_words.h` with `{NAME}` and `{AGE}`. Personal ones go in the Pi's roasts file as `NAME: ROAST`, which the deploy keeps. On birthdays the scores come every third screen. Also `PREVIEW_ROASTS`.
  - **CHANGELOG:** 1.6.0.
  - **TIMELOG:** a line for 2026-12-06, cross-checked with `claude-hours.py`.
- [ ] **Step 3: Run `tests/run.sh`.** Expected: all pass.
- [ ] **Step 4: Commit** with the message "Deploy keeps the roasts; README and release 1.6.0 (#20)".
