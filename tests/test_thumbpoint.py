"""The optional panel may only act on the configured touchpad and bounded settings."""
import tempfile
from pathlib import Path
from unittest import TestCase, mock

from thumbpoint import control


class TrackpadTests(TestCase):
    def test_settings(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                control, "SETTINGS", Path(tmp) / "state/settings"):
            self.assertEqual(control.settings(), (1, 8, 100, 100))
            control.save(["1", "12", "125", "75"])
            for value in ("17", "0", "1.5", "-4", "99999", "<img src=x>"):
                with self.assertRaises(ValueError):
                    control.save(["1", value, "125", "75"])
            self.assertEqual(control.settings(), (1, 12, 125, 75))
            control.SETTINGS.write_text("bad data")
            self.assertEqual(control.settings(), control.DEFAULTS)

    def test_only_stable_touchpad_links(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                control, "BY_PATH", Path(tmp)), mock.patch.object(control, "output") as query:
            node = Path(tmp) / "event4"
            node.touch()
            link = Path(tmp) / "platform-event-mouse"
            link.symlink_to(node)
            query.return_value = "ID_INPUT_TOUCHPAD=1\n"
            self.assertEqual(list(control.devices()), [link])
            query.return_value += "ID_INPUT_KEYBOARD=1\n"
            self.assertEqual(list(control.devices()), [])
            with self.assertRaises(ValueError):
                control.inspect_pad(link)

    def test_device_swap_refused(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                control, "ROOT", Path(tmp)), mock.patch.object(control, "inspect_pad") as inspect:
            (Path(tmp) / "device.json").write_text('{"path":"pad","name":"original"}')
            inspect.return_value = dict(name="changed")
            with self.assertRaisesRegex(ValueError, "identity"):
                control.selected()

    def test_profile_switches(self):
        with tempfile.TemporaryDirectory() as tmp:
            runtime = Path(tmp)
            for mode in ("strip-on", "strip-off", "two-finger"):
                control.select_mode(runtime, mode)
                self.assertEqual(control.get_mode(runtime), mode)
                self.assertEqual(len(list(runtime.iterdir())), 1)
            with self.assertRaises(ValueError):
                control.select_mode(runtime, "../bad")
            self.assertEqual(control.get_mode(runtime), "two-finger")

    def test_position(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                control, "RIGHT", Path(tmp) / "state/top-right"):
            control.select_position("right")
            self.assertTrue(control.RIGHT.exists())
            with self.assertRaises(ValueError):
                control.select_position("../bad")
            control.select_position("center")
            self.assertFalse(control.RIGHT.exists())

    def test_halo(self):
        with tempfile.TemporaryDirectory() as tmp, mock.patch.object(
                control, "NO_HALO", Path(tmp) / "state/no-halo"):
            control.set_halo("off")
            self.assertTrue(control.NO_HALO.exists())
            with self.assertRaises(ValueError):
                control.set_halo("bad")
            control.set_halo("on")
            self.assertFalse(control.NO_HALO.exists())
