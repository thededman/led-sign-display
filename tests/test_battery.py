"""Tests for the low-battery shutdown (pi/battery.py): reading the PiSugar 2's voltage, the
percentage curve, when it warns and shuts down, and the warning on the sign."""
import pathlib
import sys
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent
sys.path.insert(0, str(ROOT / "pi"))
import battery  # noqa: E402


def watch(**kw):
    return battery.Watch(warn_at=10, shutdown_at=5, samples=6, **kw)


def feed(w, volts, times=6):
    """The actions from feeding the same reading several times."""
    return [a for a in (w.step(volts) for _ in range(times)) if a]


class Voltage(unittest.TestCase):
    def test_decodes_the_chips_registers(self):
        self.assertAlmostEqual(battery.decode_voltage(0x00, 0x00), 2.6, places=3)
        self.assertAlmostEqual(battery.decode_voltage(0x00, 0x10), 3.700, places=2)  # 4096 steps
        self.assertAlmostEqual(battery.decode_voltage(0xFF, 0x1F), 2.6 + 8191 * 0.26855 / 1000, places=4)

    def test_below_the_base_voltage(self):
        self.assertLess(battery.decode_voltage(0xFF, 0x3F), 2.6)

    def test_level_follows_pisugars_curve(self):
        self.assertEqual(battery.level(4.20), 100)
        self.assertEqual(battery.level(4.16), 100)
        self.assertAlmostEqual(battery.level(3.66), 10.0)
        self.assertAlmostEqual(battery.level(3.505), 3.2 + (0.015 / 0.03) * 3.3)
        self.assertEqual(battery.level(3.10), 0)
        self.assertEqual(battery.level(2.90), 0)


class Decisions(unittest.TestCase):
    def test_full_battery_does_nothing(self):
        self.assertEqual(feed(watch(), 4.0, 20), [])

    def test_waits_for_a_minute_of_readings(self):
        w = watch()
        self.assertEqual(feed(w, 3.40, 5), [])
        self.assertEqual(w.step(3.40), "shutdown")

    def test_warns_once_then_shuts_down(self):
        w = watch()
        self.assertEqual(feed(w, 3.62, 12), ["warn"])  # about 9%
        self.assertEqual(feed(w, 3.45, 6)[-1:], ["shutdown"])

    def test_charging_takes_the_warning_off(self):
        w = watch()
        feed(w, 3.62)
        self.assertEqual(feed(w, 3.85), ["clear"])  # plugged in: the voltage climbs
        self.assertEqual(feed(w, 3.62), ["warn"])   # and runs down again later

    def test_a_reading_just_over_the_line_keeps_the_warning(self):
        w = watch()
        feed(w, 3.62)
        self.assertEqual(feed(w, 3.67), [])  # 10.3%: not enough to call it charging

    def test_one_missed_reading_is_skipped(self):
        w = watch()
        feed(w, 3.62)
        self.assertEqual(w.step(None), None)
        self.assertEqual(len(w.readings), 6)

    def test_a_silent_board_means_it_isnt_on_battery(self):
        w = watch()
        feed(w, 3.62)
        self.assertEqual([w.step(None) for _ in range(3)], [None, None, "clear"])
        self.assertEqual(len(w.readings), 0)
        self.assertEqual(feed(w, 3.62, 5), [])  # starts counting again

    def test_ignores_impossible_readings(self):
        w = watch()
        feed(w, 4.0)
        self.assertEqual(feed(w, 0.0) + feed(w, 2.2) + feed(w, 5.5), [])
        self.assertAlmostEqual(w.average(), 4.0)

    def test_charger_plugged_in(self):
        w = watch()
        feed(w, 3.45)
        self.assertFalse(w.plugged_in(3.47))
        self.assertTrue(w.plugged_in(3.60))   # a jump well above the last minute
        self.assertTrue(w.plugged_in(3.70))   # or over the warning level


class Messages(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        d = pathlib.Path(self.dir.name)
        self.settings, self.saved = d / "settings", d / "battery-message"
        self.settings.write_text("brightness=2\npaused=0\nskip=4\nmessage=GO TEAM\nscores=1\nteam=\nshow=auto\n")
        self.sign = battery.Sign(str(self.settings), str(self.saved))

    def tearDown(self):
        self.dir.cleanup()

    def message(self):
        return battery.read_message(str(self.settings))

    def test_warning_replaces_the_message_and_keeps_the_rest(self):
        self.sign.show(battery.WARNING)
        self.assertEqual(self.message(), battery.WARNING)
        self.assertEqual(self.settings.read_text(),
                         "brightness=2\npaused=0\nskip=4\nmessage=LOW BATTERY - PLUG ME IN\nscores=1\nteam=\nshow=auto\n")
        self.assertEqual(self.saved.read_text(), "GO TEAM")

    def test_the_message_comes_back(self):
        self.sign.show(battery.WARNING)
        self.sign.show(battery.GOODBYE)  # the first message is still the one to put back
        self.sign.restore()
        self.assertEqual(self.message(), "GO TEAM")
        self.assertFalse(self.saved.exists())

    def test_an_empty_message_comes_back_empty(self):
        self.settings.write_text("message=\nshow=auto\n")
        self.sign.show(battery.WARNING)
        self.sign.restore()
        self.assertEqual(self.settings.read_text(), "message=\nshow=auto\n")

    def test_a_new_message_from_the_phone_stays(self):
        self.sign.show(battery.WARNING)
        battery.write_message(str(self.settings), "HELLO")
        self.sign.restore()
        self.assertEqual(self.message(), "HELLO")
        self.assertFalse(self.saved.exists())

    def test_after_a_restart_the_goodbye_comes_off(self):
        self.sign.show(battery.GOODBYE)
        battery.Sign(str(self.settings), str(self.saved)).restore()
        self.assertEqual(self.message(), "GO TEAM")

    def test_restore_with_nothing_saved_leaves_the_message(self):
        self.sign.restore()
        self.assertEqual(self.message(), "GO TEAM")

    def test_no_settings_file_yet(self):
        self.settings.unlink()
        self.sign.show(battery.WARNING)
        self.assertEqual(self.settings.read_text(), "message=LOW BATTERY - PLUG ME IN\n")
        self.sign.restore()
        self.assertEqual(self.message(), "")

    def test_words_fit_the_signs_font(self):
        letters = set(" !\"#$%&'()*+,-./0123456789:;<=>?@ABCDEFGHIJKLMNOPQRSTUVWXYZ")
        for text in (battery.WARNING, battery.GOODBYE):
            self.assertLessEqual(set(text), letters)


class Goodbye(unittest.TestCase):
    """The last 20 seconds: says goodbye on the sign, and stops if a charger goes in."""

    def setUp(self):
        self.shown = []
        self.sign = type("FakeSign", (), {"show": lambda _, text: self.shown.append(text)})()
        self.w = watch()
        feed(self.w, 3.45)

    def test_says_goodbye_then_powers_off(self):
        reads = iter([3.45] * 10)
        self.assertTrue(battery.goodbye(self.w, self.sign, lambda: next(reads), lambda s: None))
        self.assertEqual(self.shown, [battery.GOODBYE])

    def test_plugging_in_stops_it(self):
        reads = iter([3.45, 3.75])
        self.assertFalse(battery.goodbye(self.w, self.sign, lambda: next(reads), lambda s: None))
        self.assertEqual(self.shown, [battery.GOODBYE, battery.WARNING])
        self.assertEqual(len(self.w.readings), 0)  # a fresh minute of readings before deciding again
        self.assertTrue(self.w.warned)  # so the warning comes off once it shows charging


if __name__ == "__main__":
    unittest.main()
