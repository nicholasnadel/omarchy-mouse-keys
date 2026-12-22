# Mouse keys for Omarchy

Use a keyboard to move, scroll, and click the pointer on Omarchy/Hyprland.
The MK bar widget has a shortcut guide, service controls, and an optional [Trackpad](#trackpad) tab.
[Kanata](https://github.com/jtroo/kanata) handles the keyboard input below the
desktop shell. Adding the widget never installs or starts Kanata automatically.

**Status:** Experimental. The Kanata configuration and installer have been
validated on an ARM64 Omarchy MacBook. Holding D for pointer movement worked
on its Apple keyboard; typing and speed sequences passed Kanata's simulator.
Other keyboard models still need testing.

## Trackpad

Open **MK → Trackpad** to start ThumbPoint. This branch adds three modes to
the [standalone circular scrolling option on main](https://github.com/nicholasnadel/omarchy-mouse-keys#trackpad).
The helper starts off and works independently of Kanata. Installing the widget
alone grants no access to your touchpad.

Choose **Center** or **Right** under **Start zone**. Start 1 cm below the top
edge, either directly under the spacebar or about 2 cm in from the right
side. Nudge a few millimeters and hold.
A larger nudge moves faster. Return to your starting point or lift to stop.
Touches starting outside the activation area retain normal trackpad behavior.

| Mode | Gesture |
| --- | --- |
| **Two fingers** (default) | One finger points. Add a second or land both together, then nudge the pair to scroll the page. Lift either finger to recenter and resume pointing. |
| **Strip** | Nudge up or down in the middle of the spot to scroll. Start 1 cm below the top and nudge sideways to point. |
| **Classic** | One finger points. Two fingers use the normal trackpad gesture. |

**Circular scrolling** works in all three modes. Begin a small circle right
away, about 1 cm across. Turn clockwise to scroll down or counterclockwise
to scroll up. Lift to stop. The default is eight steps per turn. Adjust
pointer speed, scroll speed and circle speed independently. Changes take
effect on the next touch. Reset restores the speeds and enables circles
without changing your mode.

**Cursor halo on activation** briefly lights one arc at the pointer when
pointing starts or two arcs when scrolling starts. It also signals a switch
between those gestures. The halo fades in under half a second, stays quiet
on taps and passes clicks through. Turn it off in **MK → Trackpad** or with
`thumbpoint-zone halo off`. The user bar widget reads an activation signal
from the session runtime directory and queries the current cursor position
for that pulse. It stores no cursor coordinates.

**Precise and Hyper** apply to continuous pointing, page scrolling and
circles. Hold either Shift for ¼ speed or either Alt for 3× speed. Shift wins
if both are down. To avoid an app shortcut such as Shift plus wheel for
horizontal scrolling, touch down and briefly tap the modifier (under 160 ms)
before nudging. Tap again to reset or lift all fingers. Held keys still reach
your apps. The helper uses the Hyprland event hook and needs no keyboard
device access.

The one-finger spot measures 28 × 12 mm and starts 5 mm below the top.
Right leaves another 5 mm clear at the side. One-finger swipes starting
outside the spot stay native even when crossing it.

In Two fingers mode you can start a downward scroll right on the top rim.
Land both fingers within 120 ms of each other in the top 19 mm, with at
least one finger within 24 mm of the selected center. Nudge down and hold.
Speed levels off after about 7 mm so longer strokes keep scrolling at the
same rate. Lift both fingers to stop. Two fingers and Strip follow Hyprland’s
`input.touchpad.natural_scroll` setting at the start of each gesture. Circles
keep their dial direction.

Within the activation area ThumbPoint
temporarily suppresses pointer motion and, in Two fingers mode, native
scrolling. Libinput handles taps. The scroll helper uses the
[Wayland virtual pointer protocol](https://github.com/swaywm/wlr-protocols/blob/master/unstable/wlr-virtual-pointer-unstable-v1.xml)
for continuous page scrolling and falls back to wheel events when unavailable.

### Optional setup

Requires Omarchy with Hyprland's Lua API, a single identifiable multitouch
pad with millimeter resolution, GCC, pkg-config, libevdev, Python 3, systemd
Wayland client libraries, `wayland-scanner` and write access to `/dev/uinput`.
From the experimental plugin directory run

```sh
python3 thumbpoint/install.py --list
# Substitute the exact by-path link printed above.
python3 thumbpoint/install.py --device /dev/input/by-path/YOUR-TOUCHPAD
```

If read access is missing, run `~/.local/bin/thumbpoint-zone access`.
This explicitly requests authorization via Polkit to grant your user read
access to that single input node until it is recreated, usually at reboot.
The ACL applies to all processes running as your user. Stopping the reader
leaves that permission in place. Never grant access to the entire input group.

The helper reads touch events locally without grabbing the device or saving
touch history. It uses a transient user service, a virtual mouse and temporary
Hyprland device overrides. Other keys cancel the gesture. No keystrokes are recorded.
Start again after signing in. Mode selection lasts for the session. Speeds,
the circle switch and the start zone persist in `~/.local/state/thumbpoint/`.
Tested on an ELAN 04F3:3315 touchpad. Device names, edge behavior and palm
detection can vary.

Use `~/.local/bin/thumbpoint-zone off` before replacing the helper with
`--update` or removing it. The installer owns `~/.local/bin/thumbpoint-zone`
and `~/.local/lib/thumbpoint/zone`. Remove those separately from the plugin
if no longer needed. Run `bash thumbpoint/build.sh` for offline gesture tests
and a local build. The tests do not send input to the desktop.

## Keys

### One-handed controls

Hold `;` with your right pinky or Caps Lock with your left for 180 ms.
Release the key to type again. A quick tap sends the original key. Pause for
150 ms after typing before holding `;` so punctuation stays easy to type.
These shortcuts use US QWERTY positions.

**To keep the layer on**, hold the trigger for a beat, tap Enter and release
both keys. For the left hand, you can also press **Caps Lock + Q** together.
Press **Esc or Enter** to return to typing. The exit key is consumed. Repeating
the activation shortcut also exits, as does Q alone in the left layer.

| Action | Right hand | Left hand |
| --- | --- | --- |
| Hold | `;` | Caps Lock |
| Move up / left / down / right | I J K L | E S D F |
| Left click or drag | N or Space | V or Space |
| Middle click | M | C |
| Right click | `,` | X |
| Scroll up / down | U / O | W / R |
| Scroll with direction keys | Hold `.` | Hold Z |
| Half speed | Hold H | Hold G |

For a drag, hold Space with your thumb while steering. For four-way
scrolling, hold the scroll modifier before pressing a direction.

### Classic

| Keys | Action |
| --- | --- |
| Hold D for 250 ms | Temporarily enter mouse mode |
| D + H/J/K/L | Move left / down / up / right |
| D + V/B/N | Hold left / right / middle mouse button |
| D + S + H/J/K/L | Scroll left / down / up / right (accelerates while held) |
| Hold D + F / G | Move faster (3.8×) / slower (0.5×) |

Release D to type normally. A quick D still types the letter.
The bar button enables or disables all layouts.
The movement and scroll speeds approximate the original Karabiner behavior;
Kanata uses different units. Scrolling uses Kanata's inertial `mwheel-accel-*`
curve so speed increases the longer a scroll key is held (tunable via the
`scroll-init`, `scroll-max`, `scroll-accel`, and `scroll-decel` variables in
`~/.config/kanata/mouse-keys.kbd`).

## Install

For a fresh install of this experimental branch, clone it into the user plugin directory and enable it.

```sh
git clone --branch experimental/thumbpoint https://github.com/nicholasnadel/omarchy-mouse-keys.git \
  ~/.config/omarchy/plugins/io.github.nicholasnadel.mouse-keys
omarchy-shell shell rescanPlugins
omarchy plugin enable io.github.nicholasnadel.mouse-keys --section right
```

For trackpad gestures, follow [Optional setup](#optional-setup) above.
For keyboard controls, run the separate Kanata setup from the plugin folder.

```sh
cd ~/.config/omarchy/plugins/io.github.nicholasnadel.mouse-keys
python3 install.py --list
python3 install.py --device "Apple SPI Keyboard"
```

Choose your keyboard's exact name from `--list`; the name above is an example.
Repeat `--device` to include more than one keyboard. Once the service is
installed, the widget can stop or start it without elevated privileges.

The installer targets an Omarchy desktop with systemd, udev, Polkit or sudo,
Python 3, `git`, and `rust` (`/usr/bin/cargo` and `/usr/bin/rustc`). It builds
Kanata 1.12.0 from a pinned source commit if that version is not already at
`~/.local/bin/kanata`. The build uses
`--no-default-features`, which omits Kanata's command action.

To inspect the generated Kanata configuration and udev rule first, add
`--preview /tmp/mouse-keys-preview`. Preview mode does not install or change
system state.

The installer checks that the requested keyboard is connected, validates the
Kanata config and systemd unit, and refuses to overwrite a different existing
file. It installs a user service and a udev rule that grants the active desktop
user access only to the selected keyboard devices. The rule runs before
systemd applies seat ACLs, so access follows the active desktop user. The
installer reprocesses connected selected keyboards and removes its old
`90-kanata-mouse-keys-uaccess.rules` rule if that file is unchanged. A system
authentication prompt is expected for the rule. The service starts with the
graphical session. If you plug in a selected keyboard later, Kanata matches it
by name.

## Upgrading an existing layout

**Switching from 0.4:** On the right, N now left-clicks, M middle-clicks
and comma right-clicks. Period replaces comma for four-way scrolling.
Caps Lock is now a tap-or-hold key.

Updating the widget updates the shortcut guide. The installed Kanata file
stays in place to preserve local changes. From the updated plugin directory,
preview the new layout with your original device flags and compare the files.

```sh
preview=$(mktemp -d)
python3 install.py --device "Apple SPI Keyboard" --preview "$preview"
diff -u ~/.config/kanata/mouse-keys.kbd "$preview/mouse-keys.kbd"
```

Back up your installed configuration, merge the changes you want, then
run the Kanata check below before restarting the user service with
`systemctl --user restart kanata-mouse-keys.service`.

## Check

```sh
systemctl --user is-active kanata-mouse-keys.service
journalctl --user -u kanata-mouse-keys.service -n 20 --no-pager
~/.local/bin/kanata --check --cfg ~/.config/kanata/mouse-keys.kbd
```

Try a physical keypress after installation. To stop the mapping, run:

```sh
systemctl --user disable --now kanata-mouse-keys.service
```

Kanata's emergency exit is **Left Control + Space + Escape**. The service
restarts on failure, so a successful emergency exit leaves it stopped.

To remove the installed files after disabling the service, review and delete
`~/.config/kanata/mouse-keys.kbd`,
`~/.config/systemd/user/kanata-mouse-keys.service`, and
`/etc/udev/rules.d/72-kanata-mouse-keys-uaccess.rules`, then run
`sudo udevadm control --reload-rules` and
`systemctl --user daemon-reload`. The compiled Kanata binary can remain if
another configuration uses it.

Reboot before switching users after removing the rule. Reloading udev rules
does not clear an ACL already granted on a connected keyboard; a reboot
recreates its device node without this plugin's access rule.

Then remove the bar widget with:

```sh
omarchy plugin remove io.github.nicholasnadel.mouse-keys
```

Removing the widget alone leaves the Kanata service and keyboard permissions
in place. Stop the service first if you no longer want the keyboard mapping.

## Tests

Run `python3 -m unittest discover -s tests`. For the keyboard simulations,
put Kanata 1.12.0's `kanata_simulated_input` on PATH before running the tests.
The tests use a temporary configuration and send no input to your desktop.

## Scope

The repository contains no third-party binary or personal keyboard names.
The installer fetches the pinned Kanata source only when it needs to build
the binary. It does not modify Omarchy's packaged files or Hyprland bindings.
Kanata's [configuration guide](https://github.com/jtroo/kanata/blob/main/docs/config.adoc)
documents the mouse actions and layers used here.

The scripts and configuration in this repository are MIT licensed. Kanata
itself has its own license and is obtained from its upstream repository.
