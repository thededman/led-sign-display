# LED Sign

![The Thanksgiving show: a turkey struts in, gobbles and struts off](docs/images/thanksgiving.gif)

A 64×8 LED message sign made from eight MAX7219 8×8 LED modules, run by an **Arduino UNO**
or a **Raspberry Pi Zero W**. It plays animated holiday shows with pixel-art characters and
jokes. On the Pi it **picks the show by the date** (and plays a birthday show on the birthdays
you add), shows **live NFL scores**, and has a **phone page** for typing your own messages.

Everything here is open source (MIT license): the code, the 3D-printable case and holder,
and the tools that made the pictures on this page.

## What it looks like

On the Pi the sign picks its show by the date. **Thanksgiving** plays from Nov 1, about 85
seconds a pass:

| | |
|---|---|
| ![HAPPY THANKS GIVING! with falling leaves](docs/images/thanksgiving-giving.png) | ![A turkey says GOBBLE!](docs/images/thanksgiving-turkey.png) |
| Leaves fall, then HAPPY / THANKS / GIVING! drop in | A turkey struts in and gobbles |
| ![A pumpkin pie and PIE TIME!](docs/images/thanksgiving-pie.png) | ![The end of a joke, CHICKEN!, with a turkey parading behind](docs/images/thanksgiving-parade.png) |
| A pumpkin pie gets eaten: NOM! NOM! BURP! | Jokes scroll by with a parade behind them |
| ![IT'S GOOD! beside the goalposts](docs/images/thanksgiving-field-goal.png) | ![The finale message scrolling](docs/images/thanksgiving-finale.png) |
| A field goal… IT'S GOOD! | HAPPY THANKSGIVING FROM OUR HOUSE TO YOURS! |

**Christmas** takes over the day after Thanksgiving, until Dec 25:

![Snow falls, MERRY CHRISTMAS! drops in, and Santa's sleigh flies by](docs/images/christmas.gif)

| | |
|---|---|
| ![Santa's sleigh and two reindeer flying across](docs/images/christmas-sleigh.png) | ![A Christmas tree with presents either side](docs/images/christmas-tree.png) |
| Santa's sleigh and reindeer: HO HO HO! | A tree whose lights twinkle, and presents |
| ![A snowman with stick arms, and BRRR!](docs/images/christmas-snowman.png) | ![5 SLEEPS TILL CHRISTMAS!](docs/images/christmas-sleeps.png) |
| A snowman is built ball by ball and shivers | How many sleeps are left |

**New Year** plays from Dec 26 to Jan 1. On New Year's Eve, whatever is playing, the sign
counts down the last couple of minutes to midnight, the final ten seconds in big digits in
step with the Pi's clock:

| | |
|---|---|
| ![The year 2027](docs/images/newyear-year.png) | ![A champagne bottle and POP!](docs/images/newyear-pop.png) |
| The year rolls over, then fireworks | A champagne cork pops… |
| ![Two glasses and CHEERS!](docs/images/newyear-cheers.png) | ![10, the start of the countdown](docs/images/newyear-countdown.png) |
| …and two glasses clink: CHEERS! | 10, 9, 8… HAPPY NEW YEAR! |

The **Birthday** show plays all day on each birthday you add on the phone page, with their
names, and **roasts the birthday people** all day long, by name and new age (good-natured;
the neighbors can read it too), with the scores after every third screen. More holidays are on the way
([#6](https://github.com/thededman/led-sign-display/issues/6)); Halloween comes back, rebuilt,
next October:

| | |
|---|---|
| ![ALEX! doing the wave beside a balloon](docs/images/birthday-names.png) | ![A birthday cake and WISH!](docs/images/birthday-cake.png) |
| **Birthday**: the names do the wave | Candles, a wish, then the cake gets eaten |
| ![BUT ALEX IS, the middle of a roast scrolling by](docs/images/birthday-roast.png) | |
| "WE'D ROAST ALEX HARDER, BUT ALEX IS ALREADY WELL DONE." | |
| ![WELCOME!](docs/images/halloween-welcome.png) | ![Three jack-o'-lanterns](docs/images/halloween-pumpkins.png) |
| **Halloween**: WELCOME! | Jack-o'-lanterns, bats, ghosts and a BOO! finale |

On the Pi, **every other screen is today's NFL scores** (on a birthday, after every third
screen), three games at a time with a bouncing football:

![A scores screen: a football, then DET 24 @ DAL 21](docs/images/nfl-scores.png)

And the **phone page** (open `http://ledsign.local` on the same Wi-Fi) lets anyone in the
house see which show is on and pick another, type a message, add birthdays, set the
brightness, pick a favorite team, and skip or pause:

<img src="docs/images/phone-page.png" alt="The phone page: which show is on, a message box, birthdays, brightness, NFL scores with a favorite team, and today's games" width="360">

## What you need

- **Eight MAX7219 8×8 LED modules**, 32 mm square, chained in a row (single modules or two
  4-in-1 boards both work).
- **A controller**, either:
  - an **Arduino UNO**: the simplest; its 5 V pins match the display. No Wi-Fi.
  - a **Raspberry Pi Zero W**: adds the phone page and live scores. Its pins are 3.3 V,
    which drove our display fine; see [Wiring](#wiring) if yours doesn't.
- **Jumper wires**: five, female to female for the Pi, male to female for the UNO.
- **5 V USB power**: a phone power bank or charger. At the default brightness the whole sign
  draws about 150–300 mA. (A PiSugar battery board on the Pi gives 2–3 hours unplugged.)
- **Optional**: a 3D printer for the [case or bat holder](#3d-printed-case-and-holder), and an
  SN74AHCT125 level-shifter chip if your display ignores 3.3 V signals.

## Wiring

The modules chain together: each module's **OUT** header feeds the next module's **IN**. Your
controller connects to the **IN** header of the first module, labeled VCC, GND, DIN, CS and
CLK.

### Arduino UNO

![Wiring diagram: display VCC to 5V, GND to GND, DIN to pin 11, CS to pin 10, CLK to pin 13](docs/images/wiring-uno.svg)

| Display IN | UNO pin |
|---|---|
| VCC | 5V |
| GND | GND |
| DIN | 11 |
| CS  | 10 |
| CLK | 13 |

### Raspberry Pi Zero W

![Wiring diagram: display VCC to pin 2, GND to pin 6, DIN to pin 19, CLK to pin 23, CS to pin 24](docs/images/wiring-pi-zero.svg)

| Display IN | Pi Zero pin |
|---|---|
| VCC | 2 (5V) |
| GND | 6 (GND) |
| DIN | 19 (GPIO10, SPI MOSI) |
| CLK | 23 (GPIO11, SPI SCLK) |
| CS  | 24 (GPIO8, SPI CE0) |

Pin 1 is the header corner nearest the SD card; odd pins are on the inside row. **VCC goes
on pin 2**: 5 V on any other pin can damage the Pi. Wire it with the Pi switched off.

**If the display stays dark or shows garbage on the Pi**, its 3.3 V signals may be too weak
for your modules. Put an SN74AHCT125 (DIP-14) in between: pin 14 to 5V, pin 7 to GND, pins
1, 4, 10, 12 and 13 to GND; GPIO10 into pin 2 and pin 3 to DIN; GPIO11 into pin 5 and pin 6
to CLK; GPIO8 into pin 9 and pin 8 to CS.

An ESP32 won't drive these modules without that chip either (its pins are 3.3 V, and ours
stayed dark). For Wi-Fi without a Pi, an **Arduino UNO R4 WiFi** works like the UNO: same
5 V pins and wiring, plus Wi-Fi on board.

## Option A: Arduino UNO

The UNO version runs the show on its own: no Wi-Fi, no scores, no phone page.

1. Install [PlatformIO](https://platformio.org) (the VS Code extension, or
   `pip install platformio`) and plug the UNO into your computer.
2. **Check the wiring** (see [First run](#first-run-find-your-displays-orientation)).
3. Put your display's layout number in `src/config.h` as `ORIENTATION`. The UNO has room for
   one show, `UNO_SHOW` in the same file (Thanksgiving, Christmas or New Year; the birthday
   show needs the phone page's names, so it's Pi only). With no clock, the UNO skips the sleeps
   count, the year and the countdown. Then upload it:

   ```bash
   pio run -t upload
   ```

4. Unplug it from the computer and plug it into a USB power bank or charger. It starts by
   itself, and a 10,000 mAh bank lasts all night. (A 9 V battery on the barrel jack works
   too, but only for about two hours.) Brightness is `BRIGHTNESS` in `src/config.h` (0–15,
   default 2).

## Option B: Raspberry Pi Zero W

The Pi version adds the phone page, live NFL scores, and starts by itself about 40 seconds
after power-on.

1. **SD card.** In [Raspberry Pi Imager](https://www.raspberrypi.com/software/) choose
   Raspberry Pi Zero, then Raspberry Pi OS Lite (32-bit). In the customisation steps set the
   hostname `ledsign`, a user and password, your Wi-Fi and its country, your time zone (game
   times on the sign use it), and turn on SSH (public-key authentication with your
   computer's key is easiest).

   The Pi Zero W only joins **2.4 GHz** Wi-Fi with **WPA2**. On a newer Wi-Fi 7 or WPA3-only
   router it may not get on at all: allow WPA2 on the 2.4 GHz band, use an "IoT" network,
   or move it closer to the router.

2. **Wire** the display as above, then power the Pi up.
3. **Install** from your computer (replace `you` with the user you chose):

   ```bash
   pi/deploy.sh --setup you@ledsign.local
   ```

   That copies the program over, turns on the Pi's SPI pins, builds it on the Pi (about
   45 seconds) and installs it to start at every boot. It asks for your Pi password at the
   steps that need `sudo`. Later updates are just `pi/deploy.sh you@ledsign.local`.

4. **Check the wiring and orientation** (see [First run](#first-run-find-your-displays-orientation)):
   `ssh you@ledsign.local`, then `sudo systemctl stop led-sign`, run `ledsign --test` or
   `ledsign --finder`, Ctrl-C, and `sudo systemctl start led-sign`. Put the layout number in
   `src/config.h` and run `pi/deploy.sh` again.
5. **Phone page.** Open `http://ledsign.local` on a phone on the same Wi-Fi. A new message
   scrolls by straight away, then takes every other joke's turn until you clear it. There's
   no password, so anyone on your Wi-Fi can use it.

**Shows by the date.** Once the Pi has the time from the internet, `pi/scores.py` picks the
day's show (the calendar is in `pi/season.py`): Thanksgiving from Nov 1 to Thanksgiving Day,
Christmas from the next day to Dec 25, New Year from Dec 26 to Jan 1, and the Birthday show
all day on every birthday you add on the phone page. Holidays without a show yet play
Thanksgiving for now. The phone page shows "Automatic: …" and can pick any
show; a pick stays on until you set it back to Automatic. Offline, the sign keeps the show it
had. Birthdays are kept on the Pi, and `pi/deploy.sh` keeps a copy in `~/.led-sign/` on your
computer and puts them back if the SD card is ever re-flashed.

**Birthday roasts.** On a birthday the show roasts each birthday person in turn. The general
roasts are in `src/shows/birthday_words.h`: some for any age and a set for particular ages (21
and 26 so far), with `{NAME}` and `{AGE}` filled in from the phone page's Birthdays list (add a
birth year to get the age ones). Personal roasts, the ones about the people themselves, are
kept only on the Pi, never in the repo: put them in `/var/lib/led-sign/roasts`, one
`NAME: ROAST` a line, with the name as it is on the Birthdays list, in the sign's letters, and
`{NAME}` or `{AGE}` if you like. Each person's own roasts come up every other time it's their
turn, and the sign picks up changes to the file straight away. They come back on that
person's birthday every year, so take them off afterwards by emptying the file
(`: > /var/lib/led-sign/roasts`). Don't delete it: `pi/deploy.sh` keeps a copy of the file
in `~/.led-sign/` and puts it back whenever the Pi has none, as after a re-flash, like the
birthdays. On a birthday the scores come after every third screen.

**NFL scores.** `pi/scores.py` checks ESPN's public scoreboard (unofficial, no key needed)
every 30 seconds while games are on, and every other screen of the show (on a birthday, after
every third screen) is a scores ticker:
`BUF 17 @ KC 21 Q3 4:32`, `NYG 10 @ DAL 24 FINAL`, `MIA @ NE 1:00 PM`. The phone page turns
scores on or off and sets a favorite team whose game shows every time. With no games today
there are no scores screens.

**Power.** Any USB power bank or charger in the Pi's power port. With a PiSugar battery
board it runs 2–3 hours on battery; keep it plugged in to run all day. If the battery runs
completely flat, the Pi may not rejoin Wi-Fi until it's restarted on USB power.

## First run: find your display's orientation

Module makers wire their LEDs differently, and the chain can enter from either end, so the
sign needs to know its layout: a number from 0 to 15 in `src/config.h` (`ORIENTATION`).
Garbage on the display almost always means this number, or the wire order, is wrong.

**1. Wiring test** (UNO: `pio run -e uno-wiring -t upload`; Pi: `ledsign --test`). On the
UNO it tries the three signal wires in all six orders, 5 seconds each, each with its own
shape: square outline, X, plus, centre dot, two squares, four corners. A clean square on all
8 modules means the wiring matches the table. Any other clean shape means wires are swapped:
the serial monitor (`pio device monitor`) prints which pin each wire is really on for each
shape (`X: DIN 13, CLK 11, CS 10`), so move them to match the table. On the Pi, `--test`
shows the square only; if it isn't clean, check the wires against the Pi table.

**2. Orientation finder** (UNO: `pio run -e uno-finder -t upload`; Pi: `ledsign --finder`).
It tries the 8 ways a module's LEDs can be wired, 4 seconds each: every module shows an F
with a column of dots beside it. When the F's look like normal F's, count the dots:
`ORIENTATION` is `(dots − 1) × 2`, plus 1 if the cable enters at the right-hand end of the
sign (seen from the front). The Pi version also prints the number for each step. If the
show's words then come out in the wrong module order, add or remove that 1.

The sign these instructions were written on is `ORIENTATION 5`: modules mirrored left to
right, cable at the right-hand end.

## Make it yours

Each show is in `src/shows/`: `thanksgiving.cpp`, `christmas.cpp`, `newyear.cpp` and
`birthday.cpp`, each with its own `_words.h` and `_sprites.h`.

- **Words**: everything a show says is in its `_words.h`: greetings, lists, the jokes and the
  birthday roasts. The font (`src/font.h`) has capital letters, digits and the usual
  punctuation.
- **Pictures**: the turkey, reindeer, snowman, cake and friends are 8×8 pixel art in the `_sprites.h`
  files, one byte per row, so you can draw your own with `0b00111100`-style rows.
- **Animations**: the scenes are in the show's `.cpp`; its `run…()` function at the bottom
  sets their order. Effects every show shares (dissolves, drop-in words, the parade, confetti,
  fireworks, the scores screen and the New Year's Eve countdown) are in `src/effects.cpp`.
- **A new show**: add its files to `src/shows/`, a line to the table in `src/show.cpp`, and
  its name to `SHOWS` in `pi/season.py` (and its dates to the calendar there).
- **Try it on your computer first**: `tools/preview/build.sh` runs the show and writes
  `tools/preview/build/preview.html`, which plays every frame on a picture of the sign.
  With `PREVIEW_SCORES=file` it adds scores screens from a file of game lines, with
  `PREVIEW_TODAY=tools/preview/samples/christmas.today` it plays that day's show (with
  `PREVIEW_ROASTS=tools/preview/samples/roasts` for personal roasts on a birthday), and with
  `PREVIEW_CLOCK="2026-12-31 23:58:30"` it has a clock (try that one for the countdown).
  `tools/preview/screenshots.py` turns moments of a preview into the pictures on this page
  (needs `pip install pillow`).
- **The Pi program without a Pi**: `make -C pi term` builds `pi/ledsign-term`, which draws the
  sign in a terminal. With a folder for its files (`mkdir -p /tmp/sign`), these run the
  phone page (at http://localhost:8033), the scores and calendar service, and the sign, each
  in its own terminal:

  ```bash
  python3 pi/web/server.py --port 8033 --settings /tmp/sign/settings --scores /tmp/sign/scores --today /tmp/sign/today --birthdays /tmp/sign/birthdays
  ```

  ```bash
  python3 pi/scores.py --out /tmp/sign/scores --settings /tmp/sign/settings --today /tmp/sign/today --birthdays /tmp/sign/birthdays
  ```

  ```bash
  LEDSIGN_SETTINGS=/tmp/sign/settings LEDSIGN_SCORES=/tmp/sign/scores LEDSIGN_TODAY=/tmp/sign/today pi/ledsign-term
  ```
- **Tests**: `tests/run.sh` runs them all: the calendar, the phone page server, the show
  table and the today file.

## 3D-printed case and holder

Everything prints face down exactly as exported, with no supports. Our settings for PLA
on a 225 mm bed: 0.2 mm layers, 3 walls, 15 % infill, adhesion Skirt or None. Both designs
are Python scripts with every size at the top (`pip install manifold3d numpy`), and
`holder/viewer.html` shows them in 3D (`python3 -m http.server --directory holder 8032`,
then open http://localhost:8032/viewer.html).

### Plain case

![The plain case: a black frame around the LED strip](docs/images/plain-case.png)

A frame around the display only, open at the back, with a Command strip pad at each end. A
bay at the right-hand end holds the sideways cable plug, and a slot underneath lets the wires
out. Print `holder/stl/case-left.stl`, `case-right.stl` and `pins.stl` together: about
1–1.5 hours and 64 g.

1. Push two pins into one half (a drop of super glue holds them) and press the halves together.
2. Lay the case face down and lower the LED strip in from the back, LEDs down, with the plug
   in the bay. Feed the wires out through the slot and tape across the module backs.
3. One Command strip on each end pad, and press it to the wall or door for 30 seconds.

`python3 holder/case.py` rebuilds it.

### Bat door holder

![The bat holder: the sign is the bat's body between two big wings](docs/images/bat-holder.png)

A Halloween bat whose body is the sign: the right wing hides an UNO, the left wing a power
bank, and it hangs with Command strips.

| File | Print time | Notes |
|---|---|---|
| `fit-test.stl` | ~10 min | Print first: slide it onto an end module to check the fit |
| `pins.stl` | ~5 min | Four alignment pins |
| `right-half-uno.stl` | ~1.5–2 h, ~63 g | 216 × 176 mm |
| `left-half-power-bank.stl` | ~1.5–2 h, ~62 g | 216 × 176 mm |

Too tight or too loose on the fit test: change `FIT` in `holder/holder.py` (0.1 mm steps)
and run it again. Hang it with small Command strips: two on each wing post and one each on
the bat's head and feet.

## Project layout

| Path | What it is |
|---|---|
| `src/config.h` | Pins, orientation, brightness, the UNO's show |
| `src/shows/` | The shows: scenes, words and 8×8 pixel art |
| `src/effects.cpp` | Drawing and effects every show shares |
| `src/show.cpp` | Which shows there are, and which one plays |
| `src/today.cpp` | Reading the Pi's today file |
| `src/sprites.h` | The football on the scores screen |
| `src/font.h` | 5×7 letters |
| `src/matrix.cpp`, `src/matrix_map.h` | Driving the MAX7219 chips (map shared with the Pi) |
| `src/main.cpp` | UNO setup, the wiring test and orientation finder |
| `pi/` | The Pi program, SPI driver, phone page, scores and calendar, services and deploy script |
| `tests/` | `tests/run.sh` runs every test |
| `holder/` | 3D-printable case and bat holder, their scripts and the 3D viewer |
| `tools/preview/` | Run the show on a computer; make screenshots |
| `CHANGELOG.md` | What changed in each release |

## License

MIT: see [LICENSE](LICENSE). Use it, change it, share it.
