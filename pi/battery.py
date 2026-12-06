#!/usr/bin/env python3
"""Shuts the Pi down cleanly before its PiSugar 2 battery runs flat, so the SD card is never
cut off in the middle of a write (twice, a flat battery left the Pi unable to join Wi-Fi until
its SD card was flashed again).

Every 10 seconds it reads the battery voltage from the PiSugar 2's power chip (an IP5209 at
I2C address 0x75) and turns the last minute's average into a percentage with PiSugar's own
curve. At 10% it puts LOW BATTERY - PLUG ME IN on the sign as the phone message; at 5% it says
BATTERY FLAT - TURNING OFF and powers the Pi off. Plugged in again (the voltage climbs), or
after a restart, the message the warning replaced comes back.

While the Pi runs from its own USB power port the PiSugar 2 switches itself off and doesn't
answer, so then there's nothing to watch. Charging the battery needs the PiSugar's own port.

    python3 battery.py                              watch (the led-sign-battery service, as root)
    python3 battery.py --status                     print the battery voltage and level once
    sudo python3 battery.py --shutdown-at 60 --dry-run   try the warning and goodbye now,
                                                    without powering off

Needs I2C on (sudo raspi-config nonint do_i2c 0) and python3-smbus2.
"""
import argparse
import collections
import os
import pathlib
import subprocess
import sys
import tempfile
import time

ADDRESS = 0x75  # the PiSugar 2's IP5209; its clock chip is at 0x32
# Volts to percent, from PiSugar's own software (pisugar-power-manager-rs, ip5209.rs)
CURVE = [(4.16, 100.0), (4.05, 95.0), (4.00, 80.0), (3.92, 65.0), (3.86, 40.0), (3.79, 25.5),
         (3.66, 10.0), (3.52, 6.5), (3.49, 3.2), (3.10, 0.0)]
LOWEST, HIGHEST = 3.0, 4.5  # a reading outside these is a glitch: the board cuts out near 3.0 V
WARNING = "LOW BATTERY - PLUG ME IN"
GOODBYE = "BATTERY FLAT - TURNING OFF"


def decode_voltage(low, high):
    """Battery volts from the IP5209's two voltage registers (0xA2 low byte, 0xA3 high)."""
    if high & 0x20:  # below 2.6 V: a negative 14-bit count
        steps = ((high | 0xC0) << 8 | low) - 0x10000
    else:
        steps = (high & 0x1F) << 8 | low
    return (2600 + steps * 0.26855) / 1000


def level(volts):
    """Percent left, 0-100, along the curve."""
    for i, (v, pct) in enumerate(CURVE):
        if volts >= v:
            if i == 0:
                return pct
            v_up, pct_up = CURVE[i - 1]
            return pct + (volts - v) / (v_up - v) * (pct_up - pct)
    return 0.0


class Watch:
    """Decides from the readings, one every 10 seconds: "warn", "clear" (take the warning off),
    "shutdown", or None."""

    def __init__(self, warn_at=10, shutdown_at=5, samples=6):
        self.warn_at, self.shutdown_at = warn_at, shutdown_at
        self.readings = collections.deque(maxlen=samples)  # a minute of them
        self.misses = 0
        self.warned = False

    def average(self):
        return sum(self.readings) / len(self.readings) if self.readings else None

    def step(self, volts):
        """volts is None when the board didn't answer."""
        if volts is None:
            self.misses += 1
            if self.misses < 3:
                return None  # one missed reading: skip it
            # Silent for half a minute: the Pi is on its own USB power and the board is off
            self.readings.clear()
            return self._clear()
        self.misses = 0
        if not LOWEST <= volts <= HIGHEST:
            return None
        self.readings.append(volts)
        if len(self.readings) < self.readings.maxlen:
            return None
        pct = level(self.average())
        if pct <= self.shutdown_at:
            return "shutdown"
        if pct <= self.warn_at and not self.warned:
            self.warned = True
            return "warn"
        if pct > self.warn_at + 3:  # a little over the line, so it doesn't flicker
            return self._clear()
        return None

    def _clear(self):
        if not self.warned:
            return None
        self.warned = False
        return "clear"

    def plugged_in(self, volts):
        """A charger going in lifts the voltage at once: well above the last minute's average,
        or above the warning level."""
        avg = self.average()
        return (avg is not None and volts >= avg + 0.1) or level(volts) > self.warn_at


def read_message(path):
    try:
        for line in pathlib.Path(path).read_text().splitlines():
            key, _, value = line.partition("=")
            if key == "message":
                return value
    except OSError:
        pass
    return ""


def write_message(path, text):
    """Puts text on the settings file's message= line and keeps every other line."""
    try:
        lines = pathlib.Path(path).read_text().splitlines()
    except OSError:
        lines = []
    out, done = [], False
    for line in lines:
        if line.startswith("message="):
            if done:
                continue
            line, done = "message=" + text, True
        out.append(line)
    if not done:
        out.append("message=" + text)
    write_text(path, "".join(line + "\n" for line in out))


def write_text(path, text):
    """Writes the whole file at once, so the sign never reads half of it. It stays the sign
    user's file (the owner of its folder) even though this runs as root."""
    folder = os.path.dirname(path) or "."
    fd, tmp = tempfile.mkstemp(dir=folder)
    with os.fdopen(fd, "w") as f:
        f.write(text)
    os.chmod(tmp, 0o644)
    if os.geteuid() == 0:
        owner = os.stat(folder)
        os.chown(tmp, owner.st_uid, owner.st_gid)
    os.replace(tmp, path)


class Sign:
    """The warning goes on the sign as the phone message; the message it replaced is kept in
    the saved file until it goes back."""

    def __init__(self, settings, saved):
        self.settings, self.saved = settings, saved

    def show(self, text):
        if not os.path.exists(self.saved):
            write_text(self.saved, read_message(self.settings))
        write_message(self.settings, text)

    def restore(self):
        try:
            before = pathlib.Path(self.saved).read_text()
        except OSError:
            return  # nothing of ours is showing
        if read_message(self.settings) in (WARNING, GOODBYE):  # else the phone page changed it
            write_message(self.settings, before)
        os.remove(self.saved)


def goodbye(watch, sign, read, sleep, seconds=20):
    """Says goodbye on the sign for about 20 seconds, then True to power off; False if a
    charger went in meanwhile."""
    sign.show(GOODBYE)
    for _ in range(seconds // 5):
        sleep(5)
        volts = read()
        if volts is not None and watch.plugged_in(volts):
            sign.show(WARNING)  # until the readings show it charging
            watch.readings.clear()
            watch.warned = True
            return False
    return True


class Board:
    """The PiSugar 2 on I2C bus 1. Only ever reads."""

    def __init__(self):
        try:
            from smbus2 import SMBus
        except ImportError:
            sys.exit("battery: needs python3-smbus2 (sudo apt install python3-smbus2)")
        try:
            self.bus = SMBus(1)
        except OSError as e:
            sys.exit(f"battery: no I2C bus ({e}); turn it on with: sudo raspi-config nonint do_i2c 0")

    def volts(self):
        """The battery voltage, or None if the board doesn't answer (it's off)."""
        for _ in range(3):
            try:
                return decode_voltage(self.bus.read_byte_data(ADDRESS, 0xA2),
                                      self.bus.read_byte_data(ADDRESS, 0xA3))
            except OSError:
                time.sleep(0.05)
        return None


def describe(volts):
    if volts is None:
        return "PiSugar 2 not answering: off, because the Pi is on its own USB power"
    return f"PiSugar 2: {volts:.2f} V, about {level(volts):.0f}%"


def main():
    parser = argparse.ArgumentParser(description="Shuts the Pi down cleanly before its battery runs flat.")
    parser.add_argument("--settings", default="/var/lib/led-sign/settings")
    parser.add_argument("--saved", default="/var/lib/led-sign/battery-message",
                        help="where the message the warning replaced is kept")
    parser.add_argument("--warn-at", type=float, default=10, help="percent (default 10)")
    parser.add_argument("--shutdown-at", type=float, default=5, help="percent (default 5)")
    parser.add_argument("--every", type=float, default=10, help="seconds between readings")
    parser.add_argument("--status", action="store_true", help="print the battery level once and stop")
    parser.add_argument("--dry-run", action="store_true", help="everything but powering off")
    args = parser.parse_args()

    board = Board()
    if args.status:
        print(describe(board.volts()))
        return
    sign = Sign(args.settings, args.saved)
    sign.restore()  # a warning left from before the restart comes off
    watch = Watch(max(args.warn_at, args.shutdown_at), args.shutdown_at)
    answering, logged_at = None, 0.0
    while True:
        volts = board.volts()
        action = watch.step(volts)
        # A line in the log when the board starts or stops answering, and every 5 minutes
        if (volts is not None) != answering or (volts is not None and time.monotonic() - logged_at > 300):
            print(describe(watch.average() or volts), flush=True)
            answering, logged_at = volts is not None, time.monotonic()
        if action == "warn":
            print(f"Battery low ({level(watch.average()):.0f}%): warning on the sign", flush=True)
            sign.show(WARNING)
        elif action == "clear":
            print("Battery charging or on USB power: warning off", flush=True)
            sign.restore()
        elif action == "shutdown":
            print(f"Battery flat ({level(watch.average()):.0f}%): powering off", flush=True)
            if goodbye(watch, sign, board.volts, time.sleep):
                if args.dry_run:
                    print("Dry run: would power off now", flush=True)
                    sign.restore()
                    return
                subprocess.run(["systemctl", "poweroff"], check=False)
                time.sleep(600)  # the shutdown stops this service
                return
            print("Charger plugged in: staying on", flush=True)
        time.sleep(args.every)


if __name__ == "__main__":
    main()
