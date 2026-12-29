**Test build of OpenBF1942-Plus for Windows (64-bit).** An independent reimplementation of the Battlefield 1942 engine: it contains no game files and needs a copy of Battlefield 1942 that you own.

**The news: a skirmish now plays like one.** Choose where to appear and with which kit on the original's own spawn screen, over the large map; see the scoreboard; pick weapons from the original's weapon bar with the keys or the mouse wheel; pause with Esc.

**Play:** unzip, run `play.bat`: SINGLEPLAY → INSTANT BATTLE → a level → START. The first start can take a minute or two with nothing on screen: the programs are not signed, and some antivirus programs check them first. `README.txt` has the controls.

**New since v0.3.0, in our own window:**
- Spawn screen (Enter), large map (M), scoreboard (Tab), weapon bar (1–6 or the wheel, left mouse takes the lit one).
- Esc pauses the game behind the menu; menu and game share one window.
- Arms, sniper's scope, tank tracks and landing gear are where the game's data puts them; every seat sees its own vehicle.
- A mark on the crosshair when a shot hits; sounds no longer cut out in large battles.
- Scores follow the game's own settings.

**On the server, with the original game or our window:**
- Aircraft and ships move by the original's laws; soldiers run, jump and land as in the original.
- Every barrel fires, shots go where the original shows them, and hits are told.
- Binoculars, the scout's artillery camera, the engineer's detonator and radio messages between players work.
- Crashes of the server and of clients from damaged network data are fixed.

To try it: run `server.bat` (Berlin with bots), then in a command prompt in your Battlefield 1942 folder:

```
BF1942.exe +restart 1 +game bf1942 +joinServer 127.0.0.1:14567 +isInternet 0
```

From another PC, use the server PC's address.

**We need your reports.** One person has played this: skirmishes, and the original game on our server on Berlin, El Alamein and Midway. What we most want to know:
- Other levels, and two or more people on the same server.
- Any crash: what you were doing just before.

Open an [issue](https://github.com/OpenGamePlus/OpenBF1942-Plus/issues/new/choose) with the level, what happened, what the original does, and `play.log` or `server.log` (they show player names, and `server.log` IP addresses: edit them out if you prefer).

**Known gaps:** the server does not show in the game's server list; the scoreboard, landing gear and spawn choice have not been tried with the original game on our server; the menu's campaign, multiplayer and options screens do nothing yet; the engineer's wrench repairs nothing; cars are not calibrated; bots get stuck in places. It is a test server: use it at home or with people you trust, not as a public one on the internet.

Not affiliated with Electronic Arts or DICE. Licence: AGPL-3.0; SDL2 (zlib), libepoxy (MIT) and Jolt Physics (MIT) under their own licences, included in the zip.
