"""Exercise the generated layout with Kanata's simulated input binary."""

from pathlib import Path
import re
import shutil
import subprocess
import tempfile
import unittest

import install


SIMULATOR = shutil.which("kanata_simulated_input")


@unittest.skipUnless(SIMULATOR, "kanata_simulated_input is not on PATH")
class MouseKeysTests(unittest.TestCase):
    def simulate(self, keys):
        with tempfile.TemporaryDirectory() as directory:
            cfg = Path(directory) / "mouse-keys.kbd"
            cfg.write_text(install.render(["Test Keyboard"])[0])
            script = Path(directory) / "keys.txt"
            script.write_text(f"t:300 {keys} t:300\n")
            result = subprocess.run(
                [SIMULATOR, "-c", str(cfg), "-s", str(script)],
                check=True, text=True, stdout=subprocess.PIPE, stderr=subprocess.STDOUT,
            )
            return "\n".join(line for line in result.stdout.splitlines()
                             if line.startswith(("out:", "out🖰:", "scroll:")))

    def test_punctuation(self):
        for keys in ("d:; t:40 u:;", "d:a t:40 u:a d:; t:260 u:;"):
            with self.subTest(keys=keys):
                self.assertIn("out:↓SColon\nout:↑SColon", self.simulate(keys))

    def test_steering_and_scrolling(self):
        for key, direction in zip("ijkl", ("Up", "Left", "Down", "Right")):
            with self.subTest(key=key):
                press = f"d:{key} t:60 u:{key}"
                drag = self.simulate(f"d:; t:210 d:spc t:10 {press} u:spc u:;")
                self.assertRegex(drag, rf"(?s)↓Left.*move {direction}.*↑Left")
                scroll = self.simulate(f"d:; t:210 d:, {press} u:, u:;")
                self.assertIn(f"scroll:{direction}", scroll)
                self.assertNotIn("move ", scroll)

    def test_buttons_and_direct_scroll(self):
        events = self.simulate("d:; t:210 d:m t:30 u:m d:n t:30 u:n "
                               "d:u t:80 u:u d:o t:80 u:o u:;")
        for action in ("↓Right", "↑Right", "↓Mid", "↑Mid", "scroll:Up", "scroll:Down"):
            self.assertIn(action, events)

    def test_precision(self):
        def distance(modifier):
            events = self.simulate(f"d:; t:210 {modifier} d:i t:200 u:i u:h u:;")
            return sum(map(int, re.findall(r"move Up,(\d+)", events)))

        slow = distance("d:h")
        self.assertGreater(slow, 0)
        self.assertLess(slow, distance(""))

    def test_releasing_semicolon_before_comma_returns_to_typing(self):
        output = self.simulate("d:; t:210 d:, t:25 u:; t:20 d:j t:30 u:j u:,")
        self.assertEqual(output, "out:↓J\nout:↑J")

    def test_classic_layout(self):
        self.assertIn("move Left", self.simulate("d:d t:300 d:h t:40 u:h u:d"))
        self.assertIn("scroll:Down", self.simulate("d:d t:300 d:s d:j t:60 u:j u:s u:d"))
