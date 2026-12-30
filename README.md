<p align="center"><img src="images/banner.png" alt="Project Liberty" width="640"></p>

# Project Liberty Builder

Builds a PlayStation 2 ISO of Liberty City from **your own PC copy of GTA IV**. It runs on a real PS2 (OPL) and on PCSX2.

**No game files are included here.** The builder reads the copy installed on your computer and converts it there.

<p align="center">
  <img src="images/screenshots/driving-r88.gif" alt="Driving a taxi through Star Junction, r88" width="400">
  <img src="images/screenshots/helicopter.gif" alt="Helicopter tour over Alderney City" width="400">
</p>
<p align="center"><sub>Left: r88. Right: recorded in an earlier build.</sub></p>

## New in r88

Main improvements since r80, the previous public version:

- **Story:** original missions converted from the game's scripts, with their cutscenes, dialogue, phone calls and rooms. Not all of them can be finished yet.
- **City:** holes in walls and pavements closed; loading follows the streets ahead of you; the far city is lighter to read and draw.
- **Vehicles:** original parts, paint, lights and handling; they tip over, dent, lose parts and their glass breaks.
- **People:** bodies fall with physics and react to where they are hit.
- **Weapons:** 16, with damage, range and rate of fire from the original files; cover works.
- **Interface:** new pause menu, radar, phone and loading screens with the original art.

Full list: [What's new](WHATS_NEW.md). The previous public version, r80, is in the [`r80` branch](../../tree/r80).

**Many clips and pictures on this page are from earlier builds** and are marked; the game has changed since then.

The same drive through Star Junction, in both versions:

| r80 | r88 |
|---|---|
| <img src="images/screenshots/driving.gif" alt="r80: parts of the road and buildings arrive late" width="400"> | <img src="images/screenshots/driving-r88.gif" alt="r88: the same crossing with the road complete" width="400"> |

Both were recorded in the emulator at 10 pictures per second: they show how the city loads, not the frame rate.

Mission scenes from r88:

<p align="center">
  <img src="images/screenshots/china-shop.gif" alt="Vlad's mission at the China shop" width="270">
  <img src="images/screenshots/brucie-garage.gif" alt="Brucie's garage" width="270">
  <img src="images/screenshots/michelle.gif" alt="Michelle's apartment" width="270">
</p>

Niko's door in Hove Beach, before and after:

| Before (r87, not published) | r88 |
|---|---|
| <img src="images/screenshots/door-r87.jpg" alt="r87: the door is missing" width="400"> | <img src="images/screenshots/door-r88.jpg" alt="r88: the door is there" width="400"> |

## What this project is NOT!

Project Liberty is **not a port of GTA IV** nor of **RAGE Engine**. It is an attempt to recreate something close to the original Grand Theft Auto IV's sandbox experience on the PlayStation 2, within the limits of the console: 32 MB of main memory, 4 MB of video memory and a slow disc.

- The PS2 program is an engine written from scratch in C by Claude Code. It does not run GTA IV's code.
- The city, characters, vehicles, animations and sounds are converted from your copy and heavily reduced: fewer polygons, smaller textures, simpler lighting.
- Physics, driving, AI, police and menus are remade. They imitate the original and do not behave exactly like it.
- **The story is not complete and there is no multiplayer.** Part of the original missions is playable. See [What's new](WHATS_NEW.md).

[What is in it](#what-is-in-it) · [Performance, draw distance and loading](#performance-draw-distance-and-loading) · [Known problems and what is missing](#known-problems-and-what-is-missing)

## You need

- Windows 10 or 11, 64-bit
- GTA IV for PC, installed (tested with the Complete Edition, 1.2.0.59)
- For the original radio songs: the **Radio Restoration** mod, installed in GTA IV **before** you build. Rockstar removed many songs from the PC version in 2018, and the builder can only use what is in your copy. It looks for `update\pc\audio\sfx\RADIO_RESTORATION.rpf`. Without the mod, all 21 stations are still built, just without those songs. The mod is not included here.
- [Blender 5.2](https://www.blender.org/download/) (free). Newer versions are accepted but have not been tested
- 25 GB of free disk space; 16 GB of RAM recommended

## How to use

1. Download `ProjectLibertyBuilder.exe` and open it.
2. Check the three folders. It usually finds GTA IV and Blender by itself.
3. Click **Build ISO**.

A full build takes about 2 to 3 hours on a 10-core PC. You can stop at any time: the next build continues from where it was. Your GTA IV folder is only read, never changed.

When it finishes, `ProjectLiberty-PS2.iso` is in the output folder. Temporary files are removed along the way; the small `work` folder that stays next to it can be deleted.

## Play

- **PCSX2:** open the ISO.
- **PS2 with a Burnt Disc (NOT TESTED!):** In theory, the best possible way for playing this game.
- **PS2 with OPL:** the ISO is close to 4 GB, too big for a FAT32 file. Copy it to the USB drive with USBUtil, which splits it.

## What is in it

### The city

- Broker, Queens, Bohan, Algonquin and Alderney, with no loading screen between them.
- Day and night, rain, thunder, moving clouds, and shadows that follow the time of day.
- Swimming, tunnels, bridges, and a subway you can ride.
- Radar, full map with a marker, and neighborhood names.

<p align="center">
  <img src="images/screenshots/street.jpg" alt="A street by day" width="270">
  <img src="images/screenshots/sunset.jpg" alt="The same city at sunset" width="270">
  <img src="images/screenshots/night.jpg" alt="Algonquin at night" width="270">
</p>
<p align="center"><sub>Recorded in an earlier build.</sub></p>

### Places you can enter

About 30 interiors, plus the subway stations:

| Type | Places |
|---|---|
| Homes | Roman's apartment (Hove Beach), Bohan, Middle Park, Alderney, and the Algonquin penthouse |
| Food | Burger Shot, Cluckin' Bell, Superstar Cafe, Homebrew Cafe, a diner |
| Bars and clubs | Comrades Bar, Irish pubs, Hercules, Maisonette 9, Bahama Mamas, the Lost clubhouse |
| Shows | Perestroika (8 acts) and the Split Sides comedy club (6 sets) |
| Shops | Gun shops, Russian clothes shop, Modo, Perseus, luxury car dealer |
| Other | Majestic Hotel, hospital, Libertonian museum, TW@ internet cafe, airport, Roman's cab depot, Memory Lanes bowling |

<p align="center">
  <img src="images/screenshots/apartment.jpg" alt="Apartment" width="270">
  <img src="images/screenshots/bowling.jpg" alt="Memory Lanes bowling" width="270">
  <img src="images/screenshots/cafe.jpg" alt="Superstar Cafe" width="270">
</p>
<p align="center"><sub>Recorded in an earlier build.</sub></p>

### Vehicles: 100 models

- 88 cars, vans, trucks and buses, including police, ambulance and fire truck
- 8 motorcycles and scooters
- 3 helicopters
- 1 boat

Drifting, crash damage, headlights that break, horns, sirens, shooting from the car, car wash, respray, taxi rides, and a fire truck that puts out fires.

### People

- 72 pedestrian models, including a paramedic and a firefighter
- 4 police models (NOOSE included), 8 gang members and bikers, and 11 shop workers and performers
- 3 members of The Lost, only if your copy has the Episodes installed
- Roman, Little Jacob, Brucie and Michelle, called by phone. Roman and Jacob ride along and talk (37 conversations)

### Cutscenes

The original scenes of the converted missions play inside them. Ten more can be played from the phone (Debug > Scenes): Opening: the Platypus, The Cousins Bellic, Vlad, Bull in a China Shop, Rigged to Blow, Wrong is Right, Darko, It's Your Call, Dmitri's end and Pegorino's death. They have sound but no subtitles.

<p align="center">
  <img src="images/screenshots/cutscene.gif" alt="Opening cutscene on the Platypus" width="400">
  <img src="images/screenshots/cutscene.jpg" alt="Niko and another sailor on the Platypus" width="400">
</p>
<p align="center"><sub>Recorded in an earlier build.</sub></p>

### Things to do

- On foot: run, jump, climb, crouch, roll, swim, take cover, fight and shoot
- Story missions converted from the original scripts, started on the map or by phone
- 16 weapons: knife, bat, pool cue, 2 pistols, 2 shotguns, 2 submachine guns, 2 assault rifles, 2 sniper rifles, grenades, Molotov and rocket launcher
- Wanted level with roadblocks (3 stars), NOOSE (4) and a helicopter (5); you can surrender
- Ambulances and firefighters that answer calls
- Bowling, pool, helicopter tours, shows, eating, drinking and getting drunk
- Clothes you can combine, sleeping, and saving to the memory card
- 21 radio stations with hosts
- 4:3 or 16:9, optional anti-aliasing, bloom, fog distance and vibration

<p align="center">
  <img src="images/screenshots/police.jpg" alt="Shooting with two wanted stars" width="400">
  <img src="images/screenshots/taxi.jpg" alt="Choosing a taxi destination" width="400">
</p>
<p align="center"><sub>Recorded in an earlier build.</sub></p>

## Performance, draw distance and loading

This is where the PS2 shows its limits.

**Frame rate.** The target is 30 FPS, and it is not locked. In the emulator, r88 averaged 29.7 to 30 FPS on four drives through traffic; the heaviest mission averaged 23. Busy streets, explosions and crowded interiors such as Bahama Mamas can drop below it. It was played on a real PS2 (OPL, USB) and ran well, but **there are no measured frame rates from a real console to show**. PCSX2 does not reproduce the speed of the PS2's graphics hardware, so smooth in the emulator does not prove smooth on the console.

**Draw distance is short.** Fog hides where the city ends. These are the distances set in r88 when playing from the ISO (the same as in earlier builds; what improved is how much of the city arrives in time):

| Fog setting (Display menu) | Full detail | Simplified buildings | Fog is solid at |
|---|---|---|---|
| Near (default) | 34 m | 106 m | 95 m |
| Normal | 65 m | 150 m | 145 m |
| Far | 65 m | 177 m | 215 m |

Fog can also be turned off. Past the simplified buildings there is only a very rough version of the city. Longer distances mean more to load and more to draw.

**Chunk loading is visible.** The city does not fit in memory, so it is read from the disc in 32-meter pieces while you move. The usual bottleneck is reading speed; about 1 MB/s is typical over USB.

- When you drive fast, buildings often stay in their simple version. Detail fades in when you slow down.
- Sometimes a building arrives late and only the rough city is there. Measured in r88 in the emulator, reading the ISO at about 1 MB/s:

  | Drive | Nothing loaded within 100 m | No full detail within 50 m |
  |---|---|---|
  | Algonquin, 90 km/h | 0% | 9% |
  | Hove Beach, 90 km/h | 9% | 33% |
  | Third route, 90 km/h | 4% | 12% |
  | Fourth route, 119 km/h | 8% | 39% |

- The ground is loaded first, so the road should be there even when buildings are not.

<p align="center">
  <img src="images/screenshots/streaming.gif" alt="Buildings appearing late while driving fast" width="400">
  <img src="images/screenshots/alderney.jpg" alt="Alderney street with a chunk still loading" width="400">
</p>
<p align="center"><sub>Recorded in an earlier build.</sub></p>

**Crowds are small.** Expect about 7 or 8 people on a street and up to 8 cars in traffic.

## Known problems and what is missing

- Collision for fences and railings is generated automatically. Some may be missing, and some may block you where nothing is visible.
- Reduced models can show gaps, stretched parts or simplified faces.
- Memory is nearly full in some areas, such as Broker while driving.
- Brucie and Michelle follow you but have no voice.
- The car wash and respray scenes are original to this project, not GTA IV's.
- Most of GTA IV's side activities, and the later story missions.
- Some of the converted missions still stop before the end.

## If something goes wrong

Click **Build ISO** again: finished steps are skipped. If it stops at the same step, look in `work\log`; there is one text file per step.

Windows may warn about an unknown publisher because the program is not signed. You can compile it yourself: see below.

## Compile it yourself

```
powershell -ExecutionPolicy Bypass -File build.ps1
```

It uses the C# compiler that comes with Windows; there is nothing to install.

| Folder | What it is |
|---|---|
| `source` | The builder window (C#) |
| `converter` | The Python tools that convert the game data |
| `engine` | The PS2 program (`LIBERTY.ELF`), its [C source code](engine/README.md) and the PS2SDK sound driver (`AUDSRV.IRX`) |
| `images` | Logo and icon |

Command line: `ProjectLibertyBuilder.exe --auto "<GTA IV folder>" "<output folder>"`

## Legal

Fan project, not affiliated with or endorsed by Rockstar Games, Take-Two Interactive or Sony. Grand Theft Auto and PlayStation are trademarks of their owners.

The ISO and the `work` folder contain data from your copy of the game. They are for your own use: **do not share them.**

The code of this project is under the [MIT license](LICENSE). The license does not cover GTA IV, its files or anything converted from them, nor the clips and pictures of the game on this page.

Built with [PS2SDK](https://github.com/ps2dev/ps2sdk), which has its own license; `AUDSRV.IRX` is part of it.
