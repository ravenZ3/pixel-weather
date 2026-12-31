# pixel-weather

A pixel-art weather widget for the Linux desktop. The scene follows the real forecast: sunrise, noon, sunset, night, clouds, fog, rain, storms and snow.

<p>
  <img src="assets/coast-day.webp" width="49%" alt="A day on the coast, from a clear night through sunrise, rain and a thunderstorm to night again">
  <img src="assets/castle-day.webp" width="49%" alt="The same day at the castle">
</p>

- Seven scenes: Paris, San Francisco, Da Nang (the Golden Bridge in its stone hands), Mount Fuji, Rivendale (halls above waterfalls), a Pacific Northwest coast and a castle on a lake.
- Drag along the hour bars to see the rest of the day.
- Drag the picture to move the widget. It remembers where you put it.
- All the art is drawn in code. There are no image files in the program.
- Light: about 1% of a 4-thread laptop CPU in clear weather (4.5% of one core), about 7% of one core in rain, and about 45 MB of memory.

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

Or write `city=Seattle` in the settings, see below.

After that, run `pixel-weather`. To start it with your desktop:

- **Hyprland** (`hyprland.conf`): `exec-once = pixel-weather`
- **Sway** (`config`): `exec pixel-weather`
- **KDE and others:** add `pixel-weather` in the autostart settings

If the command isn't found, use the full path, `~/.local/bin/pixel-weather`.

## Settings

Comments need a line of their own. The settings live in `~/.config/pixel-weather.conf`. Run `pixel-weather` again to apply a change.

```ini
[place]
# the widget looks it up and fills in the rest
city=Seattle

[widget]
# paris, san-francisco, da-nang, fuji, rivendale, coast or castle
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

## Adding a scene

Every scene is one file in `src/scenes`. It draws what stands still and fills in a short form: where the water starts, the path of the sun, what moves. Weather, light, reflections, clouds and rain come for free. `src/scenes/scene.h` explains the form, and `src/scenes/fuji.c` is a short one to copy.

1. Write `src/scenes/your-scene.c`.
2. Add its name to the list in `src/scenes/scenes.c`.
3. Run `make check`, then look at it with `./pixel-weather --preview out.png 18 1 your-scene`. The numbers are the hour and a [WMO weather code](https://open-meteo.com/en/docs).

## Screenshots

Every scene in nine kinds of weather. The name is what goes after `scene=` in the settings.

**paris**

![The Paris scene in nine kinds of weather](assets/paris.webp)

**san-francisco**

![The San Francisco scene in nine kinds of weather](assets/san-francisco.webp)

**da-nang**

![The Da Nang scene in nine kinds of weather](assets/da-nang.webp)

**fuji**

![The Mount Fuji scene in nine kinds of weather](assets/fuji.webp)

**rivendale**

![The Rivendale scene in nine kinds of weather](assets/rivendale.webp)

**coast**

![The coast scene in nine kinds of weather](assets/coast.webp)

**castle**

![The castle scene in nine kinds of weather](assets/castle.webp)

The clips and pictures here are drawn by the widget itself, with made-up weather. To make your own:

```sh
pixel-weather --preview out.png 18 0 castle   # file, hour, WMO weather code, scene
```

## Privacy

Your chosen place, rounded to about 1 km, is sent to Open-Meteo to get the forecast. Nothing else is sent.

## Credits

- Inspired by [Aadi Chowdhury's pixel weather app](https://x.com/AadiChowdhury7/status/2135593746108387464).
- Weather data by [Open-Meteo.com](https://open-meteo.com/) (CC BY 4.0). Its free service is for non-commercial use.

MIT licence.
