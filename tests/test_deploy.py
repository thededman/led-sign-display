"""Tests for pi/deploy.sh's backups of the Pi's own files, with a stand-in ssh that runs the
commands here, on a folder standing in for the Pi's /var/lib/led-sign."""
import os
import pathlib
import subprocess
import tempfile
import unittest

ROOT = pathlib.Path(__file__).resolve().parent.parent

FAKE_SSH = r"""#!/bin/sh
# ssh [-t] HOST COMMAND: runs COMMAND here, on $FAKE_PI instead of /var/lib/led-sign
[ "$1" = "-t" ] && shift
shift
[ -n "$PI_OFFLINE" ] && exit 255
if [ -n "$DROP_ON" ]; then                   # the connection drops during this command
  case "$*" in *"$DROP_ON"*) exit 255 ;; esac
fi
case "$*" in
  *"tar xzf"*) cat > /dev/null; exit 0 ;;   # the copy of the program
  *make*) exit 0 ;;                        # the build and install
esac
sh -c "$(printf '%s' "$*" | sed "s#/var/lib/led-sign#$FAKE_PI#g")"
"""


class Backups(unittest.TestCase):
    def setUp(self):
        self.dir = tempfile.TemporaryDirectory()
        d = pathlib.Path(self.dir.name)
        self.pi, self.home, bin_dir = d / "pi", d / "home", d / "bin"
        for p in (self.pi, self.home, bin_dir):
            p.mkdir()
        ssh = bin_dir / "ssh"
        ssh.write_text(FAKE_SSH)
        ssh.chmod(0o755)
        self.env = dict(os.environ, PATH=f"{bin_dir}:{os.environ['PATH']}", HOME=str(self.home),
                        FAKE_PI=str(self.pi))
        self.backup = self.home / ".led-sign"

    def tearDown(self):
        self.dir.cleanup()

    def deploy(self, **env):
        return subprocess.run(["sh", str(ROOT / "pi" / "deploy.sh"), "someone@sign"], env=dict(self.env, **env),
                              capture_output=True, text=True, stdin=subprocess.DEVNULL)

    def test_copies_the_pis_files_here(self):
        (self.pi / "birthdays").write_text("01-02 ALEX\n")
        (self.pi / "roasts").write_text("ALEX: ALEX NAPS PRO\n")
        self.assertEqual(self.deploy().returncode, 0)
        self.assertEqual((self.backup / "birthdays").read_text(), "01-02 ALEX\n")
        self.assertEqual((self.backup / "roasts").read_text(), "ALEX: ALEX NAPS PRO\n")

    def test_puts_back_what_a_fresh_pi_is_missing(self):
        self.backup.mkdir()
        (self.backup / "birthdays").write_text("01-02 ALEX\n")
        (self.backup / "roasts").write_text("ALEX: ALEX NAPS PRO\n")
        (self.pi / "birthdays").write_text("")  # emptied on the phone page: stays empty
        result = self.deploy()
        self.assertEqual(result.returncode, 0)
        self.assertEqual((self.pi / "birthdays").read_text(), "")
        self.assertEqual((self.pi / "roasts").read_text(), "ALEX: ALEX NAPS PRO\n")
        self.assertIn("Put back the roasts", result.stdout)

    def test_a_dropped_connection_keeps_the_last_copy(self):
        """The copy here may be the only one left if the Pi's card has to be re-flashed."""
        self.backup.mkdir()
        (self.backup / "roasts").write_text("ALEX: OLD ONE\n")
        (self.pi / "roasts").write_text("ALEX: NEW ONE\n")
        result = self.deploy(DROP_ON="cat /var/lib/led-sign/roasts")
        self.assertNotEqual(result.returncode, 0)
        self.assertEqual((self.backup / "roasts").read_text(), "ALEX: OLD ONE\n")

    def test_stops_when_the_pi_cant_be_reached(self):
        result = self.deploy(PI_OFFLINE="1")
        self.assertEqual(result.returncode, 1)
        self.assertIn("Can't reach someone@sign", result.stderr)


if __name__ == "__main__":
    unittest.main()
