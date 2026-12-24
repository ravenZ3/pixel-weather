# pixel-weather

A pixel-art weather widget for the Linux desktop. The scene follows the real forecast: sunrise, noon, sunset, night, clouds, fog, rain, storms and snow.

![The coast scene in nine kinds of weather](assets/coast.png)

- Two scenes: a Pacific Northwest coast and a castle on a lake.
- Drag along the hour bars to see the rest of the day.
- Drag the picture to move the widget. It remembers where you put it.
- All the art is drawn in code. There are no image files in the program.
- Light: about 1% of a 4-thread laptop CPU in clear weather (3.5% of one core), up to about 1.5% in rain, and about 30 MB of memory.

## Install

You need GTK 4, gtk4-layer-shell, json-glib, libX11 and curl, plus a C compiler, make and pkg-config.

| Distro | Packages |
|---|---|
| Arch | `sudo pacman -S --needed base-devel gtk4 gtk4-layer-shell json-glib libx11 curl` |
| Fedora | `sudo dnf install gcc make pkgconf gtk4-devel gtk4-layer-shell-devel json-glib-devel libX11-devel curl` |
| Debian, Ubuntu | `sudo apt install build-essential pkg-config libgtk-4-dev libgtk4-layer-shell-dev libjson-glib-dev libx11-dev curl` |

Only the Arch line has been tested. Older Debian and Ubuntu releases may not have gtk4-layer-shell.

```sh
git clone https://github.com/ravenZ3/pixel-weather
cd pixel-weather
make
make install      # to ~/.local/bin; use "sudo make install PREFIX=/usr/local" for everyone
```

## Use

Pick your city once. This also starts the widget:

```sh
pixel-weather --place "Seattle"
```

After that, run `pixel-weather`. To start it with your desktop:

- **Hyprland** (`hyprland.conf`): `exec-once = pixel-weather`
- **Sway** (`config`): `exec pixel-weather`
- **KDE and others:** add `pixel-weather` in the autostart settings

If the command isn't found, use the full path, `~/.local/bin/pixel-weather`.

## Settings

Comments need a line of their own. The settings live in `~/.config/pixel-weather.conf`. Run `pixel-weather` again to apply a change.

```ini
[widget]
# coast or castle
scene=coast
# percent, 40 to 100
size=65
# top-left, top-right, bottom-left or bottom-right
corner=bottom-right
# distance from the corner
margin=16
# C or F
units=C
# 12 or 24
clock=12
```

Dragging the widget saves `x` and `y` here, and they win over `corner`. Delete both to go back to the corner.

## Where it works

| Desktop | State |
|---|---|
| Hyprland | Tested, in daily use |
| KDE Plasma (Wayland) | Tested |
| X11 | Tested on a bare X server |
| Sway and other layer-shell compositors | Should work, not tested |
| GNOME | Uses XWayland, not tested |

Reports from other desktops are welcome.

## The castle

![The castle scene in nine kinds of weather](assets/castle.png)

The weather in these pictures is made up. To make your own:

```sh
pixel-weather --preview out.png 18 0 castle   # file, hour, WMO weather code, scene
```

## Privacy

Your chosen place, rounded to about 1 km, is sent to Open-Meteo to get the forecast. Nothing else is sent.

## Credits

- Inspired by [Aadi Chowdhury's pixel weather app](https://x.com/AadiChowdhury7/status/2135593746108387464).
- Weather data by [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0). Its free service is for non-commercial use.

MIT licence.
