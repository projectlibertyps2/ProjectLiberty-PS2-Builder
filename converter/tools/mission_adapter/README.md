# Mission adapter

Turns missions of the player's own GTA IV copy into data that the PS2 engine plays. Python reads, checks and compiles; a small player in C (`engine/src/gameplay/mission.c`) runs the result. Nothing taken from the game is kept in this folder.

| File | Job |
|---|---|
| `sco.py` | reads the compiled scripts (`script*.img`, encrypted `.sco`) |
| `vm.py` | runs parts of a script on the PC, to read positions and tables |
| `texts.py` | mission texts and subtitles (`american.gxt`) |
| `natives.json` | what each game command means for the adapter |
| `engine.json` | what the PS2 engine has: characters, vehicles, rooms, cutscenes, mechanics |
| `inventory.py` | goes through every script and says what is direct, what needs adaptation and what is missing |
| `compile.py` | checks a `.mission` file and writes `MISSIONn.DAT` |
| `missions/*.mission` | the rules of each mission: names, places and text keys, never the texts |
| `missions/order.txt` | order of the files in the disc |

## Use

    python inventory.py <GTA IV folder> <output folder>
    python compile.py missions/roman1.mission <GTA IV folder> MISSION1.DAT [--check]

`compile.py` refuses a mission when a text key, a recording, a vehicle, a room or a cutscene does not exist, when a step cannot be reached, or when a difference from the original has no `adapt` line with the reason.

## Limits found

- Incompatible today (32 of 160 mission scripts): following or escaping drivers, allies that fight, the phone camera, the dancing game.
- The original logic is read, not translated line by line: the order of the objectives comes from the script and is written as rules.
- Playback was tested on PCSX2 only.
