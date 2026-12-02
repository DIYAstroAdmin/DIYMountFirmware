# MyMount

Firmware for a German equatorial telescope mount driven by two NEMA stepper motors,
running on a FYSETC E4 board (ESP32 with four TMC2209 drivers).

- LX200 protocol on the USB serial port
- ASCOM Alpaca (Telescope, interface version 4) over WiFi, with discovery
- Web page for control and configuration
- Goto, sync, tracking (sidereal, lunar, solar), pulse guiding, manual moves
- Homing with switches on the X-MIN and Y-MIN connectors
- No automatic meridian flip, no hand controller, no ST4 port

## Wiring

| Function        | E4 connector | GPIO |
|-----------------|--------------|------|
| RA motor        | X            | step 27, dir 26 |
| Dec motor       | Y            | step 33, dir 32 |
| RA home sensor  | X-MIN        | 34 |
| Dec home sensor | Y-MIN        | 35 |

The Z and E0 drivers are not used.

The home switches are analog QRE1113 reflective sensor modules, read with the ESP32's ADC.
Remove the module's own output pull-up resistor: the E4 already pulls these inputs up to
3.3V, and the module's pull-up to 5V would take the pin above the ESP32's 3.3V limit.
The status panel shows each sensor's reading in mV. Note the readings over and away from
the home target, then set the on and off levels (**Axes** panel) between the two, with
a gap between them.

## Configuration

Hardware settings are in [include/Config.h](include/Config.h). Those marked `[web]` there are
only defaults: they can be changed on the web page, are kept in flash, and then take
precedence over the file.

Set on the web page (**Axes** panel), per axis:

| Setting | When it takes effect |
|---------|----------------------|
| Microsteps, gear ratio, reverse direction | At the next restart |
| Motor current | Immediately |
| Home search direction, home switch angle | At the next *Find home* |
| Home sensor on and off levels | Immediately |

The gear ratio is the total reduction: motor revolutions per revolution of the axis.
Restarting resets the mount position to home unless the mount is parked, in which case it
starts at the park position, still parked. Park the mount before restarting.
If the microsteps and gear ratio would need more than 200,000 steps/s at the slew rate,
that axis is slowed down; the panel shows each axis' maximum speed.

Set in `Config.h` only: motor step angle, slew speed limit and acceleration, home switch
polarity and maximum search travel, pins and driver addresses.

Site, WiFi and rate defaults are also in `Config.h` and can be changed on the
**Configuration** panel.

Build and upload with PlatformIO:

```
pio run -t upload
```

## Start-up position

The controller has no encoders. At power-up it assumes the mount is in its **home position:
counterweight down, telescope pointing at the celestial pole**, unless it was switched off
parked, when it assumes the park position. Either put the mount there before switching on,
or use *Find home* (switches).

*Set park* saves the current position as the park position; *Park* slews there. Until it is
set, the park position is home.

## Checking motor directions

Do this once, from the web page, with the mount at home:

1. Turn tracking on. The RA axis must turn the way the sky moves (towards the west).
   If it turns the other way, tick *Reverse direction* for RA on the Axes panel, save and restart.
2. Go back to home (*Find home*, or restart with the mount at home). Hold **S** at 1/4 slew rate. The telescope must tip
   over towards the **western** horizon. If it tips east, reverse Dec the same way.

## Connecting

**WiFi.** With no network configured the board starts an access point named `mymount`
(password `mymount123`); the web page is at `http://192.168.4.1/`. Enter your network on the
configuration panel, save and restart. After that the page is at `http://mymount.local/`.

**Time and place.** Pointing depends on the clock and the site coordinates. The time is
taken from NTP when the board is on a network with internet access, from the browser when
the web page is opened, or from the LX200/Alpaca client. Set latitude and longitude on the
web page.

**Alpaca.** Port 80, device `telescope/0`. Clients find it through Alpaca discovery.
Slews are asynchronous only (`SlewToCoordinatesAsync`, `SlewToTargetAsync`, `SlewToAltAzAsync`).
Alt/az slews and `SyncToAltAz` need tracking off, as ASCOM requires; an alt/az slew stops at
that point in the sky without switching tracking on.

**LX200.** USB serial, 9600 baud, 8N1. Supported commands:

| Group     | Commands |
|-----------|----------|
| Position  | `:GR# :GD# :GA# :GZ# :GS# :Gm#` |
| Target    | `:Sr# :Sd# :Gr# :Gd# :MS# :CM# :CS#` |
| Motion    | `:Mn# :Ms# :Me# :Mw# :Qn# :Qs# :Qe# :Qw# :Q# :RG# :RC# :RM# :RS# :D#` |
| Guiding   | `:Mgn# :Mgs# :Mge# :Mgw#` (duration in ms) |
| Tracking  | `:Te# :Td# :TQ# :TL# :TS#` |
| Home/park | `:hF#` find home switches, `:hP#` park, `:hW#` unpark |
| Site/time | `:St# :Gt# :Sg# :Gg# :SG# :GG# :SL# :GL# :SC# :GC#`, elevation `:Sv±DDDD.D# :Gv#` (metres, OnStep extension) |
| Limits    | goto altitude `:ShsDD# :Gh#` (lowest) `:SoDD# :Go#` (highest), minutes past meridian `:SXE9,n# :GXE9#` (OnStep; `E9`/`EA` both set the one limit) |
| Info      | `:GVP# :GVN# :GVD# :GVT# :GW#`, ACK (0x06) |

## Behaviour to know about

- **Meridian.** A goto picks the pier side that keeps the counterweight down. Tracking carries
  on past the meridian by the configured limit (default 20 minutes, i.e. 5 degrees) and then stops. To continue,
  issue the goto again and the mount will swap sides.
- **Goto altitude limits.** Gotos to targets below the minimum or above the maximum altitude
  (default 0 and 90 degrees, set on the Setup tab or over LX200) are refused.
- **Park** slews to the park position (home unless changed with *Set park*) and stops tracking. Manual moves and gotos are refused
  until the mount is unparked.
- **Homing** runs past each switch at the fast rate before backing off and approaching slowly,
  so use switches that the axis can travel over (optical or hall sensors, or a cam).
- **Serial resets.** Opening the USB serial port can reset the ESP32 through the DTR line,
  which loses the mount position. Disable DTR/RTS in the client if it has the option.

## Source layout

| File | Purpose |
|------|---------|
| `include/Config.h` | Hardware and default settings |
| `src/Axis.*` | TMC2209 setup and step generation for one axis |
| `src/Mount.*` | Pointing model, goto, tracking, guiding, homing |
| `src/Astro.*` | Clock, sidereal time, coordinate helpers |
| `src/LX200.*` | LX200 serial protocol |
| `src/Alpaca.*` | ASCOM Alpaca API and discovery |
| `src/WebUI.*`, `src/WebPage.h` | Web server, JSON API and the page |
| `src/Settings.*` | Settings stored in flash |
| `src/Log.*` | Log buffer shown on the web page (`LOGD`/`LOGI`/`LOGW`/`LOGE`) |
