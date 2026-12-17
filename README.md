# Glint Spotter

Puts a map marker on the thing you are looking at with Blinding Flash or a
button press.

Aim Blinding Flash at a glint and the mod pins the object it is
lighting, out to the range you can actually see one. Or point at anything at
all and press a button, and it pins that instead. The pin lands on the world
map where the thing stands, so you can walk away and come back to it, and the
map's own Remove Marker takes it off again when you are done.

An ASI plugin for Crimson Desert, game version 2.07.02, exe 1.0.0.4090. Read the limitations
before you install it.

## What it does

- **Marks a glint automatically.** Hold Blinding Flash with a glint on your
  crosshair and a pin appears where it is, once the crosshair has held it for a
  second. Since 1.1.42 the second starts again each time the flash comes back up
  on the same spot, and the three seconds between automatic pins keep counting
  correctly on a PC that has been up for weeks. Distance is not the limit it used to be: a glint six hundred metres
  out marks as readily as one at twenty. A glint you have already looted is
  left alone, because the mod reads which ones your save has as taken.
- **Marks teleporters you haven't unlocked yet.** Flash toward an abyss ruin and
  it gets a pin like a glint does. Ruins you've already switched on are skipped.
- **Cleans up after itself.** A glint's pin comes off the map about a second
  after you pick the item up, and a teleporter's comes off when you switch it
  on. A pin you placed with the button comes off when you walk up to it.
- **Marks anything on request.** Right bumper, left bumper and A together, or
  F9 on the keyboard, pins whatever the crosshair is on. Ruins, camps, ore veins,
  bridges, dungeon mouths, shops. Anything the game keeps in its own level data,
  which is most things worth walking to.
- **Buzzes the controller when a pin lands**, because the map is not open at that
  moment and there is nothing else to tell you. `Sound=1` in the ini plays a
  sound as well, the Windows Asterisk sound or any .wav named in `SoundFile`,
  and `Notice=1` puts "Glint marked" near the top of the screen for two seconds.
- **Removes a pin with the map's own button.** Put the cursor on one and the
  prompt changes to Remove Marker, the same as for a marker you placed by hand.
  Press it and the pin goes.
- **Works on a mount.** Since 1.1.41 a rider on a wyvern or a dragon can mark
  glints and press-mark things. On a mount the game keeps the seat offset where
  the mod used to read the player's position, so nothing was pinned. The mod now
  takes the world position from the copy of it that the mount's rider holds.
- **Pins a glint behind a hill.** The flash draws glints through terrain, so a
  glint you can see is one you can mark. With `Verbose=1`, and where the game
  has collision loaded, the log says when ground rises across the sight line.

## Installing

Ultimate ASI Loader (`winmm.dll`) has to be in the game's `bin64` folder. With
the game closed, copy `GlintSpotter.asi` into `bin64` next to it. The mod
writes `GlintSpotter.ini` there the first time it runs, and never overwrites one
that's already there. From 1.1.28 the plugin is signed with a Microsoft-issued
certificate.

Start the game and load a save. The pad pulses twice when the mod is ready, a
few seconds after the world appears, once the game has finished listing its
glints.

## Using it

Both triggers do the same thing, and it is worth knowing which one you want.

**Blinding Flash** marks glints and only glints. Use it, put the
crosshair on the glint, and hold it there for about a second. The pad buzzes
when the pin lands. It is deliberately generous about aim, because nobody holds
a crosshair still while flying.

**The button** marks whatever you point at. It fires the instant you press, and
it is fussy about aim on purpose: at four hundred metres you have about eight
metres either side of the line. If it misses something, the log says how far off
the line the nearest thing was, and `Rod` in the ini is that number.

**To remove a pin**, open the map, put the cursor on it, and press the button
the prompt offers, which changes to Remove Marker exactly as it does over one of
your own. There is no extra key and no chord, and the pin goes out of the
file at the same time, so it stays gone across a reload. Most pins never need
it: `ClearTaken` takes a glint's pin off once you've looted it, and `ClearNear`
is how close you walk to a button pin before it goes, 10 metres by default, 0 to
keep them.

Both binds are yours to change. `Chord` takes controller button names, so
`Chord=LB+RB+X` or `Chord=RS` work as written. `Key` takes a key name: `F9` by
default because the game binds nothing to it, and `Insert`, `Home`, `Numpad5`,
a bare letter and the rest are all accepted, as are `LeftBracket` and
`RightBracket`. Since 1.1.42 a name the mod does not know gets an error line in
the log and the default key stays, where it used to be read as hex and could
turn `Down` into Enter. A hex code works only when it is the whole value, such as
`Key=7A`, and `Key` takes no Ctrl, Shift or Alt. The key is ignored while Ctrl or
Alt is held, so another mod's Ctrl+F9 does not drop a pin. Crimson
Route's auto-move also defaults to F9, so if you run both, change `Key` here or
rebind it there, or one press does both. The log prints both binds back in
words on startup, so you can see what it read.

A DualSense or DualShock 4 works with Steam Input off, which keeps the game's
PlayStation button pictures. The mod reads the pad directly and the names map by
position: LB is L1, RB is R1, A is Cross, B is Circle, X is Square, Y is
Triangle, Back is Share or Create, Start is Options. So the default chord is L1,
R1 and Cross. It buzzes over USB; over Bluetooth the chord works but there is no
buzz yet. `DirectPad=0` hands the pad back to Steam Input if you would rather.
Switch Pro and other pads still need Steam Input.

Everything else is in `GlintSpotter.ini` beside the plugin, and every key has a
comment saying what it does. Since 1.1.42 a line of up to 2047 characters is read
whole, so a long `Mark` or `Kinds` list is no longer cut inside a word. The two worth knowing are `Rod`, which is how
precisely a press has to be aimed, and `Kinds`, which is what Blinding Flash
is willing to mark. A press marks anything on the sight line, ore veins and
patches of sea included, and `PressKinds=1` holds it to the `Kinds` list too.
`Teleporters=0` stops it marking abyss ruins.

## Limitations

Read these before you decide whether the build is for you.

- **The pins live in a file, not in your save.** Loading a save clears every
  marker the mod placed, so the mod keeps its own list in `GlintSpotter.pins`
  beside the plugin and puts them back once you open the map. Nothing it does
  touches your save file, so uninstalling leaves nothing behind. Delete that
  file to clear every pin at once. Pins belong to the save you were in when you
  dropped them: the mod watches which save file the game opens, so a second
  character has its own. Saving into a slot you have never used before takes
  that save's pins along with it. The same file remembers what you've picked up
  that the save can't show, sealed artifacts mostly, but only from the moment
  the game saves, because reloading before that puts the item back. Through
  1.1.40 only the first 32 pins of a save came back at launch, and a pin that
  was marked twice was written to the file twice. Since 1.1.41 every pin in the
  file comes back, and a second restore takes every old pin off the map first.
  Since 1.1.42 the file is written to a `.tmp` copy and moved into place, so a
  crash or a full disk partway through leaves the old file whole instead of
  empty. A pin you remove gives its slot back, so a long session of placing and
  clearing no longer runs out at 1024.
- **After a game patch, the first load can stall for up to a minute.** The mod
  finds your character through two addresses it keeps a record of, and when a
  patch moves them it searches memory instead. That happens once per launch,
  and everything works afterwards.
- **Loading a save from inside the game costs a few seconds.** Your pins, the
  press marker and the map buttons come back within a second or two. Blinding
  Flash takes longer, up to about half a minute, because the piece it needs is
  only findable the slow way.
- **A press can mark the wrong thing.** It picks the nearest object in the
  table that your sight line passes near, and if what you are pointing at is not
  in that table, something behind it might be. The log names what it took and
  what else was close.
- **The on-screen notice is the mod's own, not the game's.** `Notice=1` draws a
  small box over the game window, because the game's own popup system has not
  been found yet. It shows in borderless and windowed play. In exclusive
  fullscreen the game may draw over it.

## Reporting a problem

`GlintSpotter.log` appears in `bin64` beside the plugin, and the run before it is
kept as `GlintSpotter.01.log`. That one is usually the log to send if you
restarted the game after the problem. `Logs` in the ini sets how many files are
kept, this run's included. It is 2 by default, so the current log and one older
one. `Logs=1` keeps a single log that every launch overwrites, and a higher
number, up to 99, keeps more of the older runs. Through 1.1.40 the mod always
kept five older logs, and an existing ini has no `Logs` line, so on upgrading
you drop to one older log and the first launch deletes `GlintSpotter.02.log`
to `.05`. Add `Logs=6` to the ini to keep as many as before. Send the log with
a note about what you were pointing at and how far away it was. That log is how nearly every fix in this mod was found, and a description
without it usually is not enough.

If a marker lands somewhere wrong, the most useful thing you can say is roughly
how far away the thing you meant was. The log prints the sight line in distance
bands, so that one number is usually enough to place the mistake.

Since 1.1.42 the log is held in memory and written by a thread of its own ten
times a second, or at once after an error line, so nothing on the game's thread
waits on the disk. The one line per 50 icon calls is now one line per ten
seconds. A log from a crash can lose up to a tenth of a second of its last
lines.

Set `Verbose=1` before a run if something is badly broken. It writes about a
thousand lines a minute and stutters the frame, so turn it back off afterwards.
Since 1.1.41 it is also the only setting that runs the ground check behind the
"behind a hill" note, for both the automatic marker and a press, which used to
cost up to 23 ms of the game's thread each time.

If the game stutters with the mod in, the `[load]` lines say whether it's the
mod. Once a minute they give how long it spent on the game's own thread and how
much CPU its own threads used. Since 1.1.41 the check that takes finished pins
off the map runs on the mod's own thread, so it no longer holds the game's
thread for 3 to 6 ms at a time, and the pin lines say how much of a pin's cost
was the game's own icon call.

## Source and licence

MIT licensed. The source, the build script and the notes from working the mod
out are at [github.com/shin2344234/glint-spotter](https://github.com/shin2344234/glint-spotter).

## Discord and Patreon

The Discord is [Shin234's Mods 'n Stuff](https://discord.gg/AZ2ztQYy74), for a
quick question or to see what is being worked on before it ships. Bug reports
still do the most good on the Nexus bugs tab, where they stay attached to the
mod.

Patreon is [patreon.com/cw/Shin234](https://www.patreon.com/cw/Shin234), from $3
a month, with the posts at
[patreon.com/cw/Shin234/posts](https://www.patreon.com/cw/Shin234/posts) because
the new layout hides them. Public mods stay free and no update or fix goes
behind a paid tier.

## Compatibility

Built against Crimson Desert executable 1.0.0.4090, game version 2.07.02. It keeps the 4014, 3999,
3850 and 3840 addresses, so it also runs on 2.07.01, 2.07.00, 2.06.01 and 2.06.00. On game version 2.05.01, exe 1.0.0.3732, use 1.1.43, which is
the last build made for it.

New in 1.1.49. Game 2.07.02 moved all 26 class vtables the mod records by
hand, so on 4090 1.1.48 would not find the pin calls, the save classes or the
pick up message. The 4090 ones are recorded now, beside the 4014 and 3999 ones,
and the mod picks the right set for the exe it runs on. Checked against the
4090 exe and not tested in play. If you play it on 2.07.02, please say how it
went, working or not.

New in 1.1.48. The 4014 addresses are recorded in the mod. 1.1.47 finds the
moved ones by searching, so it may already work for you on 2.07.01. This one is
checked against the 4014 exe and not tested in play. If you play it on 4014,
please say how it went, working or not.

New in 1.1.47. Game 2.07.00 took the class names out of the exe, all but
2,208 of 15,805. The map roots, the alert root and the camera kept theirs, but
the actor manager, the gimmick, detect, transform, special mode and status
components, the pin messages and the two table managers lost them, and the
mod had found every one of those by name. Each of those vtables was found again from the
3850 class and is recorded in the plugin, which answers with the old name when
a vtable has no locator. Every recorded address moved, and so did four fields
on the gimmick component. Played on 3999 by the author.

New in 1.1.46. Focus no longer marks glints, only Blinding Flash does. The
controller buzz after a mark runs on its own thread now, so a slow scan can't
leave it going. It is not tested in play.

New in 1.1.45. The 30 November hotfix moved 19 of the addresses the mod
records, and the two globals that hold the actor managers, by a few hundred
bytes. No layout changed. 1.1.45 has the new addresses, and the mod still finds
everything again at startup on 3840. It is not tested in play. Please report
anything that looks wrong.

A game patch moves the addresses it reads, and the mod checks each one against the
running game before touching it, so a patched game gets a mod that does nothing
rather than a crash. Since 1.1.40 it also finds the level gimmick table, the
flash check and the game's marker calls again at startup when a patch has moved
them, and the log says which ones it had to look for.

It runs alongside other ASI plugins, including Crimson Route and Master Looter.
It only ever replaces vtable slots it has verified, and it forwards to whatever
was there before, so two mods on one slot both work. Order matters for one of
them. Crimson Route only hooks the map's update while the game's own function is
still there, so the mod now waits for Route to hook it first. Through 1.1.29 it
went first, and Route drew no routes on the minimap or the world map.
