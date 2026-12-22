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

    def test_tapping_caps_and_typing_a_semicolon_before_enter(self):
        self.assertEqual(self.simulate("d:caps t:55 u:caps"),
                         "out:↓CapsLock\nout:↑CapsLock")
        output = self.simulate("d:; t:50 d:ret t:25 u:ret u:; t:200 d:j t:30 u:j")
        for key in ("SColon", "Enter", "J"):
            self.assertIn(f"out:↓{key}", output)

    def test_steering_and_scrolling(self):
        for hold, keys, wheel in ((";", "ijkl", "."), ("caps", "esdf", "z")):
            for key, direction in zip(keys, ("Up", "Left", "Down", "Right")):
                with self.subTest(hold=hold, key=key):
                    press = f"d:{key} t:60 u:{key}"
                    drag = self.simulate(f"d:{hold} t:210 d:spc t:10 {press} u:spc u:{hold}")
                    self.assertRegex(drag, rf"(?s)↓Left.*move {direction}.*↑Left")
                    scroll = self.simulate(f"d:{hold} t:210 d:{wheel} {press} u:{wheel} u:{hold}")
                    self.assertIn(f"scroll:{direction}", scroll)
                    self.assertNotIn("move ", scroll)

    def test_mirrored_buttons_held_and_latched(self):
        for hold, buttons in ((";", "nm,"), ("caps", "vcx")):
            for key, button in zip(buttons, ("Left", "Mid", "Right")):
                for latched in (False, True):
                    with self.subTest(hold=hold, key=key, latched=latched):
                        start = f"d:{hold} t:210"
                        if latched:
                            start += f" d:ret t:40 u:ret u:{hold} t:300"
                        end = "d:esc t:40 u:esc" if latched else f"u:{hold}"
                        events = self.simulate(f"{start} d:{key} t:40 u:{key} {end}")
                        self.assertEqual(events, f"out🖰:↓{button}\nout🖰:↑{button}")

    def test_direct_scroll(self):
        for hold, up, down in ((";", "u", "o"), ("caps", "w", "r")):
            with self.subTest(hold=hold):
                events = self.simulate(
                    f"d:{hold} t:210 d:{up} t:80 u:{up} d:{down} t:80 u:{down} u:{hold}"
                )
                self.assertIn("scroll:Up", events)
                self.assertIn("scroll:Down", events)

    def test_precision(self):
        def distance(hold, up, modifier):
            start = f"d:{modifier}" if modifier else ""
            end = f"u:{modifier}" if modifier else ""
            events = self.simulate(f"d:{hold} t:210 {start} d:{up} t:200 u:{up} {end} u:{hold}")
            return sum(map(int, re.findall(r"move Up,(\d+)", events)))

        for hold, up, slow in ((";", "i", "h"), ("caps", "e", "g")):
            with self.subTest(hold=hold):
                self.assertGreater(distance(hold, up, slow), 0)
                self.assertLess(distance(hold, up, slow), distance(hold, up, None))

    def test_releasing_trigger_before_scroll_key_returns_to_typing(self):
        for hold, wheel, key in ((";", ".", "j"), ("caps", "z", "f")):
            with self.subTest(hold=hold):
                events = self.simulate(
                    f"d:{hold} t:210 d:{wheel} t:25 u:{hold} t:20 d:{key} t:30 u:{key} u:{wheel}"
                )
                self.assertEqual(events, f"out:↓{key.upper()}\nout:↑{key.upper()}")

    def test_exit_latched_mode(self):
        for hold, toggle, key in ((";", "ret", "j"), ("caps", "ret", "s"), ("caps", "q", "s")):
            delay = 210 if hold == ";" else 30
            chord = f"d:{hold} t:{delay} d:{toggle} t:40 u:{toggle} u:{hold}"
            for exit_keys in ("d:esc t:30 u:esc", "d:ret t:30 u:ret", chord):
                with self.subTest(chord=chord, exit_keys=exit_keys):
                    press = f"d:{key} t:40 u:{key}"
                    events = self.simulate(f"{chord} t:300 {press} {exit_keys} t:40 {press}")
                    self.assertIn("move Left", events)
                    keyboard = [line for line in events.splitlines() if line.startswith("out:")]
                    self.assertEqual(keyboard, [f"out:↓{key.upper()}", f"out:↑{key.upper()}"])

    def test_classic_layout(self):
        self.assertIn("move Left", self.simulate("d:d t:300 d:h t:40 u:h u:d"))
        self.assertIn("scroll:Down", self.simulate("d:d t:300 d:s d:j t:60 u:j u:s u:d"))
