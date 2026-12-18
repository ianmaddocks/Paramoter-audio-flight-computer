# ParaVario feature reference

Every tile, button, sound and setting, explained. It applies to both versions of the vario:

- **Basic**: a vario with no GPS module (barometer, speaker and microphone). See [User_Guide_(basic).md](User_Guide_(basic).md).
- **Advanced**: a vario with a GPS module as well. See [User_Guide_(advanced).md](User_Guide_(advanced).md).

There is only one program: the vario finds out at power-on whether a GPS module is fitted and shows the Basic or the Advanced features accordingly. It also checks for the microphone: without one there is no background noise, engine RPM, automatic volume or Spectrum tab. If it gets this wrong, set *Microphone* under the *Audio* settings.

**Part 1** covers everything a Basic vario has, and an Advanced vario has it too (including the microphone features: background noise, engine RPM, automatic volume and the Spectrum tab). **Part 2** covers what the GPS adds; each of those features is marked *GPS Module*. On a vario without a GPS module they are simply not shown on the page.

Heights in the examples use the default unit (feet). You can switch to metres in Settings.

**The push button.** Every vario has one. What it does is explained under [Push button](#basic-buttons), and, with a GPS module, under [Push button (with GPS)](#adv-buttons).

**Contents**

- [Part 1 - Basic](#part-1---basic)
  - [Tiles](#basic-tiles) · [Banner](#basic-banner) · [Buttons and actions](#basic-buttons) · [Sounds](#basic-sounds) · [Spectrum tab](#basic-spectrum)
  - [Settings: Units and Audio](#basic-settings-units-and-audio) · [Vario](#basic-settings-vario) · [Vario tuning](#basic-settings-vario-tuning) · [Height calls](#basic-settings-height-calls) · [Takeoff and landing](#basic-settings-takeoff-and-landing) · [Wi-Fi](#basic-settings-wi-fi)
  - [Logs and system tab](#basic-system) · [Help tab](#basic-help)
- [Part 2 - Advanced](#part-2---advanced)
  - [Tiles](#adv-tiles) · [Banner](#adv-banner) · [Buttons and actions](#adv-buttons) · [Guidance](#adv-guidance) · [Sounds](#adv-sounds)
  - [Settings: Units and Audio](#adv-settings-units-and-audio) · [Takeoff and landing](#adv-settings-takeoff-and-landing) · [Glide](#adv-settings-glide) · [Landing zone](#adv-settings-landing-zone) · [Landing approach](#adv-settings-landing-approach) · [Areas](#adv-safe-area) · [Emergency](#adv-settings-emergency) · [Wind](#adv-settings-wind) · [GPS start](#adv-settings-gps-start) · [Logging](#adv-settings-logging)

Settings are changed on the Settings tab of the web page. A change is saved a moment after you make it. A setting marked **restart** takes effect after the vario is restarted: once you have changed one, a **Restart** button appears at the bottom of the Settings tab (it goes away after the restart, and also if you reload the page meanwhile).

The settings most pilots never need to change are collected in an **Advanced settings** section at the end of the list. It starts closed; tap it to open it. It holds the groups, in alphabetical order: Areas, Emergency, Glide, Landing approach, Landing zone, Logging (including *Keep this much track before takeoff*), Takeoff & landing, Vario tuning, Wi-Fi and Wind. A vario with no GPS module shows only those that apply to it: Wi-Fi, Vario tuning and Takeoff & landing (fewer settings).

---

# Part 1 - Basic

<a id="basic-tiles"></a>
## Tiles (Flight tab)

### Height AGL
How high you are above where you took off.

After you take off from the field the tile starts at 0 ft and climbs as you do, for example `328 ft`. The small line under it, such as `1450 ft MSL`, is the altitude above sea level.

"AGL" means above ground level. The vario has no way to see the ground, so it uses the spot you were standing on before the climb as zero. While you stand still it follows slow weather changes in air pressure, so it stays at 0. It stops following the moment you start climbing or sinking (see *Ground level held when climbing or sinking faster than*). The sea-level figure is the barometer's pressure altitude on a standard-pressure day, so on a Basic vario it can differ from the true altitude by the weather of the day. Advanced varios correct it from the GPS.

### Height graph
A small graph of your height over the last 10 minutes of flying. It sits in the **Vario** tile, under the climb rate.

Look at it to see how your climb or descent has gone: a steady slope up means a steady climb, a flat line means level flight. The newest height is at the right edge; the number at top left is the highest point shown.

It only records while you are flying: nothing is drawn for time on the ground, and after landing the trace stays on the screen (it is not cleared). When you take off again the new flight continues to the right of the old one, with a gap and a dotted line between them, so separate flights are not run together. The vario itself remembers the last 10 minutes flown (one point every 2 seconds), so the graph is complete as soon as you open the page, even if you opened it only now. The 10 minute span is fixed; older flying scrolls off the left edge. Switching the vario off clears it.

### Vario
How fast you are climbing (+) or sinking (-), in metres per second.

For example, `+1.5 m/s` means you gain 1.5 metres every second. `-2.0 m/s` means you lose two. A small `muted` under it means the beeps are switched off.

The number comes from the barometer, smoothed so it does not jump about. How quickly it reacts is set by *Responsiveness*.

### Flight time
Whether you are flying, and for how long.

While you fly the tile shows the elapsed time, for example `12:34`, with `Flying` under it. On an Advanced vario `· logging` is added while a flight log is being recorded. On the ground it says `Grounded`, and after a flight the line under it shows the length of that flight, for example `last flight 35:10`.

Takeoff and landing are detected automatically (see *Takeoff and landing* settings). The flight time starts at takeoff and stops at landing.

### Battery
How full the battery is, and roughly how long it will last.

For example, `~3 h 20 min`, and under it `75%`, rounded to 10 minutes and 5% (to the minute and percent under 10). The minutes left are the main value whenever the vario has an estimate (not while charging); otherwise the percentage. When the vario is on USB power the tile says `USB`, and while the battery is on charge it says `Charging`. After the charger comes off, the percentage comes down slowly for a few minutes while the battery settles.

Both come from the battery voltage and a measured discharge curve, counting down to 0 at 3.0 V, and neither goes back up while off the charger. Each time the vario is run until the battery is flat, it adjusts the curve towards your battery. See the *Battery* settings.

### Engine RPM
The engine speed, worked out from the sound the microphone hears.

For example, `5400 rpm`. It says `off` when no engine sound is recognised. A reading is only taken when two analysis windows in a row agree (a lone bad window never shows) and it is held while the vario speaks, so it does not drop out during announcements. With *Show background noise and RPM confidence on the flight tab* on, `est 5400 · conf 6.2` appears under it: the raw estimate and how sure the vario is of it.

The microphone hears the engine's firing frequency and its harmonics, and the vario finds the pattern. If the *conf* number is low the reading is not shown.

### Background noise
How loud it is around the vario, as heard by the microphone. This tile is tuning data and is **hidden** unless it is switched on in the settings.

For example, `-38 dBFS` with `vario vol 72%` under it: that is the noise level and the volume the vario beeps are currently played at. Use these numbers to set *Noise for set volume* and *Noise for full volume*.

dBFS is a scale where 0 is the loudest the microphone can measure and about -90 is silence. Louder noise is a bigger number (closer to zero). The vario ignores its own speaker, so it does not turn itself up.

<a id="basic-banner"></a>
## Banner (top of the Flight tab)

### Ready to fly
A coloured bar that says whether the vario is ready.

Green `Ready to fly` means go. Amber shows what is still missing, for example `Vario settling` for the first few seconds after power-on. The banner is a guide only; whether to fly is your decision. It disappears in flight.

A Basic vario is ready as soon as the barometer works and has settled. (An Advanced vario also waits for the GPS.) If the barometer is not detected the banner says `Barometer not working`.

<a id="basic-buttons"></a>
## Buttons and actions

### Push button
The one button on the vario.

On a Basic vario a **single press** tells you the height ("Status"), and a **double press, triple press or a hold** switches the vario beeps off or on again. You hear "Vario muted" or "Vario on" to confirm. Every press gives a short click; 0.8 s into a hold a rising tone says "keep holding" (a hold counts at 1.5 s; let go earlier and nothing happens).

Spoken calls are never muted, only the beeps. (On an Advanced vario the button does more; see Part 2.)

### Vario (page button)
Shows when the beeps sound, on the ground and in flight. Each tap moves it on:

- **Auto** (default): beeps only once takeoff has been detected.
- **Off**: no beeps, the same as three presses of the push button. Switching the vario off and on brings the beeps back.
- **On**: beeps on the ground too.

Auto and On are the *Mute until flight* setting, and are kept.

### Full screen
Hides the browser's bars so the page fills the phone screen.

Tap **Full screen**, below the Actions card, and the address bar and the phone's own bars disappear, much as they would in an installed app. The button then reads **Exit full screen**; you can also swipe down from the top edge. You have to tap it each time you open the page, because a browser only allows full screen after a tap. If the browser does not support full screen the button is not shown. That is the case on an iPhone, where Safari does not allow it; there, add the page to the Home Screen instead (Share, then **Add to Home Screen**) and open the vario from its icon: the page then opens without Safari's bars, and the Full screen button is not needed (it is hidden when the page runs that way). In full screen the page also stays upright when the phone is turned (Android Chrome; an iPhone ignores this, so use its rotation lock).

### Actions (card)
The page shows one card of buttons, headed **Actions**, and which one depends on whether you are flying, so only what is useful then is on the screen.

**On the ground:** *Status* and *Vario*. **In flight:** *Status*, *Vario* and, on an Advanced vario, *Landing support* and *Emergency support*. *Full screen* sits below the card in both phases.

Each button shows the presses of the push button that do the same: **[.]** one press, **[..]** two, **[...]** three, **[—]** hold.

### Status
Speaks your height (and the landing zone and wind on an Advanced vario), the same as one press of the push button. Tap it on the ground to check the speaker and the volume; if it is too loud or quiet, change *Speech volume*.

<a id="basic-sounds"></a>
## Sounds you hear

### Start-up beep and "Ready"
A beep when you switch on, then "Ready".

You hear a short climb beep, then a second later "Ready". The beep is at your vario volume on purpose: it lets you judge how loud the beeps will be in flight.

### Climb beeps
Beeps that tell you you are going up.

The stronger the lift, the higher the pitch and the faster the beeps. A gentle +0.5 m/s gives slow low beeps; +4 m/s gives fast high ones.

Beeps start above the *Climb threshold*. The pitch is *Base tone* plus *Tone rise per m/s* for every m/s of climb. Beeps pause while the vario is speaking.

### Sink beeps
A steady low tone when you are sinking fast.

Sinking faster than 2 m/s gives a continuous low tone that gets lower the faster you sink. It is a warning, so it cannot be missed.

It starts below the *Sink threshold*.

### Height calls
The vario says your height as you pass set heights.

For example, climbing through 250 feet you hear "250 feet". Descending through 100 feet you hear "100 feet". Every minute in flight it also tells you your current height.

Which heights are announced is set in the *Height calls* settings. Heights are above the point you took off from.

### "Take off" and "Landed"
The vario tells you when it has noticed takeoff and landing.

You hear "Take off" when you leave the ground and "Landed, flight time 35 minutes" once you are down.

### Flight time calls
The elapsed flight time, spoken every few minutes.

It is spoken as "Flight time 1 hour 5 minutes", by default every 5 minutes.

### Battery low
A warning when the battery is getting flat.

You hear "Battery low" when the voltage falls below *Low battery warning*, and it repeats every 5 minutes until you land and charge. It carries what you need to decide: "Battery low. Approximately 25 minutes remaining. Landing zone 1.2 kilometres. Turn me off until you need help landing." The minutes are said when the vario has learned them, the distance when it has a fix and a landing zone, and the advice to switch off only on an Advanced vario that has a landing zone (it remembers the flight and the landing zone when switched on again; see the advanced guide). Below *Critical battery warning* it says "Battery critical" with the same details, urgently, every minute. A battery reading that disappears in flight is "Battery reading lost", urgent, every minute. If your vario's voice clips have not been updated, the new words are skipped and you hear "Battery low" (the critical and lost calls fall back to it too).

<a id="basic-spectrum"></a>
## Spectrum tab

The Spectrum tab is off by default and is not shown in the tab list until it is switched on.

### Microphone spectrum
A graph of the sounds the microphone hears, by pitch.

Open the tab with the engine running. The tall spikes are the engine and its harmonics; use it to check the engine is picked up and to see how loud the noise is. The dashed line is the vario's own beep. *Pause* freezes the graph; *Floor* sets how deep it shows (down to -100 dBFS).

The graph only works while the tab is open, so it costs nothing in flight.

<a id="basic-settings-units-and-audio"></a>
## Settings: Units and Audio

### Height (unit)
Feet or metres.

Choose what you are used to. Everything shown on the page and every height spoken uses it, and the heights you type in settings (such as the height calls) are entered in the same unit. Default: Feet.

### Appearance
Auto, Light or Dark.

Auto follows the light or dark setting of your phone. Light and Dark keep the page that way whatever the phone does. Default: Auto.

### Volume
How loud the spoken calls are, and the base of the beeps.

The scale runs from 0 (silent) to 100 (as loud as it goes). Use *Status* while adjusting. The + and - of the Volume tile on the page, and the watch bezel, change it. Default: 15 %.

The Volume tile shows the volume now applied (large), the *Adj. factor* (how much the background noise has raised it: ×1.0 is none) and the *Volume setting*.

### Vario volume (% of Volume)
How loud the beeps are, as a percentage of the Volume.

So the beeps and the voice move together when the Volume changes. 100 % beeps as loud as the voice; the range is 0 to 120 %. Set it so the beeps are clear over your engine noise or wind but not painful. The start-up beep is at this volume, so it is a quick way to check. Default: 67 % (10 against a Volume of 15). An older setting of the beeps' own volume is turned into this percentage at the update.

### Fastest volume change
Stops the volume from changing suddenly.

If you change the volume (or the noise around you changes), the sound moves to the new volume smoothly instead of jumping. A lower number is gentler. Default: 40 % per second.

At 40 %/s, going from 10 % to 100 % takes about 2 to 3 seconds. The step is also spread over a tenth of a second inside the audio output, so there is never a click.

### Raise volume with background noise
The vario gets louder when it is noisy around you (the microphone listens for the noise).

On the ground it plays at your set volume. With the engine running it climbs towards full volume so you can still hear it. It never goes below your set volume. Default: On.

Between the two noise levels you set (below), the volume rises in proportion. The change is always gradual (see *Fastest volume change*).

### Noise for set volume (see Background noise tile)
The noise level at or below which the normal volume is used.

Read the Background noise tile when it is quiet (for example -52 dBFS) and enter that. Default: -52 dBFS.

### Noise for full volume
The noise level at which the volume reaches the *Highest volume with background noise*.

Read the tile with the engine at full power in flight (for example -30 dBFS) and enter that. Halfway between the two noise levels you get half-way between your set volume and the highest volume. Default: -30 dBFS.

### Highest volume with background noise
The most the noise can raise the volume to.

In a loud engine the microphone can sit above the full-volume noise level for the whole flight, which would keep the voice and beeps at 100 %. This stops the rise at a volume you find comfortable. A volume you set above it is left as it is. Default: 50 %.

### Volume fall time after noise drops
How slowly the volume comes back down after a loud moment.

A short burst of noise (a gust, a shout) should not make the volume go up and down. With 5 s it takes about 5 s to follow the noise down; at the default of 1 s it follows quickly. Default: 1 s.

The volume rises with the noise within about a second, but only falls at this slower pace.

<a id="basic-settings-vario"></a>
## Settings: Vario

### Mute until flight
No beeps (climb or sink) until takeoff has been detected, and none again after landing. Spoken calls are not affected. The *Vario* button on the page changes it too (Auto = on, On = off), and Off sets this and both beep settings off (the button puts them back). Default: On.

### Climb beeps
Switch the climb beeps on or off.

Turn off if you want only the sink beeps. Default: On.

### Sink beeps
Switch the sink warning tone on or off.

Turn off if you find it distracting while descending deliberately. Default: On.

### Climb threshold
How fast you must climb before the beeps start.

For example, at 0.3 m/s the beeps start once you climb faster than 0.3 m/s. Raise it to ignore weak lift; lower it to hear every hint of it. Default: 0.3 m/s.

### Sink threshold
How fast you must sink before the sink tone starts.

For example, at -2.0 m/s, sinking faster than 2 m/s starts the tone. Closer to zero (-1.0) warns sooner. Default: -2.0 m/s.

<a id="basic-settings-vario-tuning"></a>
## Settings: Vario tuning

These are in **Advanced settings**: most pilots never need to change them.

### Base tone
The pitch of the beeps at the weakest lift.

Raise it if low tones are hard to hear over the engine, lower it if a high tone tires you. Default: 700 Hz.

### Tone rise per m/s
How much the pitch rises as the lift gets stronger.

For example, at 100 Hz per m/s, +3 m/s of climb is 300 Hz higher than the base tone. Set it higher to make strong lift stand out more. Default: 100 Hz.

### Responsiveness
How quickly the vario reacts, against how steady it is.

Higher reacts faster but the beeps can be jumpy. Lower is smoother but a little late. Try small steps and fly a little. Default: 1.0.

This sets how much the barometer filter expects your vertical speed to change from moment to moment. A higher value lets it follow quick changes and also passes more noise.

### Settle time at power-on
How long the vario waits after power-on before it starts beeping.

The barometer takes a few seconds to warm up, and during that time the reading wanders, which would make false beeps. The vario stays silent until the reading has been steady for this long. The banner says `Vario settling` meanwhile. Default: 5 s. Set 0 to start at once.

If it never gets steady (for example you restarted it in the air) it starts anyway after three times this period.

### Barometer frozen after
How long an identical barometer reading must last before the vario calls the barometer broken.

A working barometer's reading always flickers in its last digit. If it stays exactly the same for this long the sensor has hung: the vario would show a calm "level flight" whatever you did, so instead it reports `Barometer not working`, silences the vario beeps, and recovers by itself when the reading moves again. Default: 5 s. 0 switches the check off (use that only if a perfectly steady reading on the bench gives false alarms).

Whatever this is set to, the vario also ignores impossible readings (not a number, or a pressure no weather or altitude can give) and a single wild sample (more than an aircraft can move in the time, 40 m/s). If the next sample agrees with the wild one it was a real step and is accepted; if not, the lone sample is dropped and never reaches the beeps.

<a id="basic-settings-height-calls"></a>
## Settings: Height calls

### Announce when climbing / Announce when descending
Switch the height calls on the way up and on the way down on or off separately.

Many pilots want calls on the way down (to the landing) and fewer on the way up. Default: both on.

### Boundaries when climbing / Boundaries when descending
The heights at which the vario speaks.

A list separated by commas, in your height unit. Climbing default: `50, 100`. Descending default: `5, 10, 15, 20, 30, 40, 50, 100`. To hear every 100 feet on the way down, type `100, 200, 300, 400, 500`.

The climbing list is only used on the way up and the descending list on the way down. Each is greyed out while its *Announce* switch is off.

### Repeat every (above last boundary)
Keeps the calls coming above your highest listed height.

For example, with a last boundary of 1000 ft and this at 500 ft you also hear "1500 feet", "2000 feet", and so on. 0 means no calls above the list. Default: 100 ft.

### Hysteresis
Stops the same call repeating when you hover at a boundary.

For example, with 10 ft, climbing through 250 ft is announced when you reach 260 ft, and it will not be announced again unless you drop to 240 ft first. Default: 10 ft.

### Periodic height every
Says your height now and then, even between boundaries.

For example, at 60 s you hear your height each minute: "400 feet". A boundary call restarts the timer. 0 turns it off. Default: 60 s.

This call is low priority: if the vario is already speaking, it is skipped rather than queued.

### Flight time every
How often the flight time is announced.

For example, at 5 min you hear "Flight time 15 minutes". 0 turns it off. Default: 10 min.

<a id="basic-settings-takeoff-and-landing"></a>
## Settings: Takeoff and landing

### Takeoff height gain without GPS
How far you must climb for the vario to decide you have taken off.

For example, at 49 ft (15 m), once you have climbed 49 ft from where you stood, you hear "Take off" and the flight starts. Lower it to detect takeoff sooner, but not so low that carrying the vario upstairs counts. Default: 20 ft (6 m).

An Advanced vario with a good GPS fix uses speed instead (see Part 2); this setting is also its fall-back when the GPS has no usable fix.

### Ground level held when climbing or sinking faster than
The climb rate above which the vario stops treating your height as "ground".

On the ground the vario's zero follows slow pressure changes so your height reads 0 ft all morning. When you start to climb faster than this it freezes the zero, so the height is measured from where you actually left the ground. Default: 0.5 m/s.

Without this, the zero would creep upwards with a slow climb and the takeoff would be missed. Set it above the speed at which the weather changes the reading (about 0.1 m/s) and below your normal initial climb.

### Landed after
How long you must be still before the vario decides you have landed.

With a good GPS speed, "still" means your ground speed is below *Landed by ground speed* for this long, **near the ground** (under *Counts as near the ground below*). Higher up it has to last *Landed above that height: wait this many times longer* times as long (default 5, so 25 s), because a paramotor holding station in a strong headwind has a ground speed near zero and is level too. Without one (a Basic vario, no GPS fix, or a weak fix) the vario cannot tell from speed, so it needs the barometer to read a steady height **and** your height to be close to the ground (see *Counts as near the ground below*), for twice this time, and never less than 60 s: with 30 s, 60 s of steady height on the ground is declared a landing and you hear "Landed, flight time ...". Default: 5 s.

Flying level in the air is never taken for a landing without a GPS speed, however long it lasts, and neither is a lost or weak GPS fix. After a landing the vario needs another climb of the takeoff height gain before it notices you are flying again.

### Counts as near the ground below
How close to the landing zone's height counts as "near the ground" when deciding that you have landed. Default: 10 ft (3 m).

Two things depend on it. With no GPS, no fix or a weak fix the vario does not know your speed and a steady height alone could be level flight, so it needs your height above the landing zone to be under this before it will declare a landing. With a good GPS speed, a landing near the ground is declared after *Landed after*, but a landing higher than this takes longer (see the next setting).

If you land on a hillside more than this above where you took off (or above the landing zone you set) and the GPS is not working, the landing will not be noticed until the GPS recovers: raise it for that. Setting it too high lets very level flight low over the ground be taken for a landing.

### Landed above that height: wait this many times longer
How much longer a still aircraft above the near-ground height must stay still before it counts as landed. Default: 5 (so 25 s with the default *Landed after* of 5 s). 1 gives the old rule (the same time at any height).

This is for a strong headwind: the vario can hold station with a ground speed near zero, level, high above the ground. That is not a landing, and it can last a minute or two, but a pilot who lands on a hillside above the landing zone is still found, just later. Raise it if you fly in strong wind; lower it if you often land well above the landing zone.

<a id="basic-settings-wi-fi"></a>
## Settings: Wi-Fi

### Network name
The name of the Wi-Fi network the vario creates.

Join it with your phone to open the web page. Like the Bluetooth name, the default is `ParaVario-XXXX` with a code unique to your vario, written into the setting by a new unit's first start and by a factory reset, so the box shows exactly the name your phone sees. Type your own name to replace it. An emptied box is refilled with the default at the next start. Restart to apply.

### Password
The password for that network.

It must be at least 8 characters. Leave it blank for an open network (not recommended). Restart to apply. Default: blank (an open network).

### Status
The first line of the Wi-Fi group: the vario's address on its own network (192.168.4.1) and how many devices are connected to it. The name is the *Network name* setting under it.

<a id="basic-system"></a>
## Logs and system tab

### Flight logs
The list of recorded flights.

Flight logs (IGC files) are made only when a GPS is fitted, so a Basic vario shows "No flights recorded yet".

### Flight log space
The storage holds the voice clips (all in one file, `voice.pak`, about 410 kB: the clips are stored at 11 kHz and played up to the speaker's 16 kHz) and the flight logs. A flight log takes about 53 bytes a second, or 190 kB an hour, and about 600 kB is left for logs, so around three hours of flying are kept before anything has to go. The pack has a version number: when the vario's is lower than the firmware needs (or there is no pack), its page installs the right one from GitHub by itself, with mobile data on; logs are kept.

When room is needed (when a flight starts with less than 60 kB free, and every 30 seconds in flight with less than 40 kB free) the vario makes it in this order, stopping as soon as there is enough:
1. **Logs from earlier days are deleted**, oldest first. Download each day's logs at the end of the day.
2. **Today's older logs are thinned**, oldest first, to one fix every 5 seconds (about a third of the size). They are still valid IGC files and the replay reads them (it uses the time of each fix).
3. **Today's other logs are cut down to the minimum an IGC file needs**: only the time, position, fix flag and the two altitudes of each fix, with no engine RPM, volumes, wind, battery or other slow values (the header's declaration of them is taken out too, so the file stays valid), first at one fix in 5 (about 8 B/s) and then at one fix in 20 (under 2 B/s). A cut-down log still shows its track in any viewer and in the replay, but the replay has no RPM, volume or wind for it.
4. **Today's older logs are deleted**, oldest first.
5. **The start of the flight being recorded is trimmed** (its oldest finished stretches go, after being thinned to one fix in 5): a flight never stops recording for want of room.

A flight is stored in stretches of about 10 minutes (a header and `.s000`, `.s001` and so on), which is what makes trimming the start, and thinning, cheap. To you it is still one `.igc` file in the list and in a download. The log list says how many more minutes of flight fit. Pressing *Delete* removes the whole flight.

### Logging
A live view of what the vario is doing, useful when something does not work as expected.

Open the Logging section and the vario's own messages scroll past. *Pause* freezes them, *Clear* empties the list, and *Save as file* keeps a copy to send to someone who is helping you. (This is not the flight log, which is the list of recorded flights above, and it is not the *Logging* group of settings, which controls flight recording.) The section opens by itself on a debug build.

**Screen events ("UI" lines).** Every time something on the Flight tab appears, disappears or changes state, the vario writes one Info line starting `UI`, with the numbers that caused it: the compass arrow, landing zone arrow and windsock appearing or hiding (a direction of travel exists when there is a fix and the ground speed is at least 1.5 m/s), the GPS tile class, the ready banner, flying and grounded (Actions card, height trace), mute, and the alert strip (barometer, no GPS fix, battery). They use the same tests as the page, on the same values. More than 30 in a minute are summarised ("N more were not logged") so a flickering tile cannot fill the log. Use them to find out why a tile came or went.

### Check for updates
Tells you whether a newer version of the vario's program has been published, and installs it.

On the Logs & system tab, under *System*, tap *Check for updates*. While your phone is connected to the vario via Wi-Fi, this action will use your mobile data to check for the latest firmware. A box shows the version installed, the latest release and a link to the release notes of a newer one, and an install button. The button reads *Install update* when there is a newer release; if the vario has the latest release, or something newer, the box says so. For something newer the button reads *Install … (older)*, which puts the latest release on the vario anyway; for the same release there is no button. If the phone cannot reach GitHub you see *Could not check*.

The install button downloads the release to your phone (mobile data again), sends it to the vario and restarts it. Keep the page open until it says *Installed*, then rejoin the vario's Wi-Fi if your phone drops it. If something goes wrong the old version keeps running. It is not possible while flying, and no password is needed. Versions can also be installed from a computer (see Maintenance in the user guide).

### Restart / Factory defaults
Restart the vario, or put every setting back to its starting value.

*Restart* is needed after changing settings marked "restart". *Factory defaults* asks first, then resets all settings and restarts. Flight logs and the learned battery curve are kept.

<a id="basic-help"></a>
## Help tab

### Help tab
The guides, one tap away.

The Help tab opens the user guide for this vario and this feature reference, with shortcuts to the sections that cover the tiles, buttons, sounds and settings this vario has.

The guides are fetched from GitHub, always in their latest version, and shown inside the page, so the phone needs internet access. A phone joined to the vario's Wi-Fi has none, so turn mobile data on, or leave the vario's network for a moment. The latest guides may describe features that a vario with older firmware does not have yet.

### Help links on the settings
Open a group of settings and a **Help** link appears at the right-hand end of its title.

Tap it to show the part of this reference that explains that group. Where a group has more to explain on this vario (for example the Units group, which also has the GPS distance and speed units), a second link, **More help**, follows the first.

---

# Part 2 - Advanced

These features need a GPS module and are marked *GPS Module*. A vario finds out by itself whether a GPS module is fitted (see the *GPS module* setting); without one these features, and their settings, are simply not shown.

<a id="adv-tiles"></a>
## Tiles (Flight tab)

### Ground speed
*GPS Module*

How fast you are moving over the ground, as measured by the GPS.

For example, `43 km/h` with `track 90°` under it, which means you are travelling due east. Change the unit in Settings (km/h, mph or knots).

On the ground a speed is only shown once the GPS has a good fix and the position has really moved with it for about 3 seconds. A vario left still can otherwise show a speed from GPS noise.

While you are moving, a small **compass** at the right shows your direction of travel against **absolute north**: a ring with the letters **N, E, S and W** on it (the N in red, at the top) and an arrow inside that turns to your track. The arrow pointing at the N means you are heading north, at the E east, between the S and the W south-west. (The Wind and Landing zone arrows are different: they are relative to your direction of travel.) The arrow is smoothed so it does not jump about, and is hidden when you are standing still.

With a weak GPS signal the speed is unreliable (it can show 40 km/h while standing still), so below 6 satellites or with poor accuracy the tile shows 0 rather than a false number.

### Glide ratio
*GPS Module*

How far you are travelling forward, measured by the GPS, for each unit of height you are losing.

For example, `6.7 : 1` means for every 1 m you sink you move forward 6.7 m. A higher number is a flatter glide, so you can go further. With the engine off, compare it with the glide ratio setting to see whether you will reach the field. Under it, `60 s avg 6.4 : 1` is the longer-term figure. When you are climbing or flying level there is no glide, so the tile shows `–`.

The big number averages the last second and moves quickly; the small one averages the last minute and is steadier. Both windows can be changed in the Glide settings. The ratio is ground speed divided by sink rate, each averaged over the window, so it already includes the wind: a headwind lowers it, a tailwind raises it. The minute average includes any climb in that minute, so after a thermal it shows the overall figure. Above 50 the tile shows `>50`. It only counts in flight, with a good GPS fix.

### Landing zone
*GPS Module*

How far away the landing zone (LZ) is, and which way to turn to it.

For example, `620 m` with `330 ft MSL` under it and a large arrow at the right: the LZ is 620 metres away and 330 feet above sea level. The arrow points to the LZ relative to the way you are travelling: straight up means it is dead ahead, pointing right means it is off to your right, pointing down means it is behind you. The arrow is smoothed so it does not jump about, and appears once you are moving (at walking pace or more). Until a landing zone is set it says `not set`.

By default the LZ is the spot where you stood before taking off. You can pick a different one (see *Use current position*).

### Wind
*GPS Module*

Where the wind comes from and how strong it is.

While you are moving, a **windsock** at the right shows the wind as it would stream from a pole: the sock points the way the wind is blowing, relative to the way you are travelling (up = a tailwind pushing you straight ahead, down = a headwind, right = wind from your left), smoothed so it does not swing about. Under it: `from 270° · 18 km/h · takeoff`, a west wind. Standing still there is no direction of travel, so the tile shows `270°` instead of the sock. The word after the dot says how it was worked out: *takeoff*, *circling* or *manual*. Before any estimate there is no Wind tile at all; it appears with the first value. Below the speed set in *Wind > Show the wind direction at or above* (0.4 in the speed unit you chose, to start with) the tile gives the figure only: no sock and no direction.

The vario has no wind sensor. It first assumes you took off into the wind (your takeoff run direction), then improves the estimate whenever you turn through about 270° by watching how your ground speed changes around the circle. If you know better, set the wind by hand in the Wind settings.

### GPS
*GPS Module*

How many satellites the GPS can see and how good the signal is.

For example, `strong` with `10 satellites · fix` under it. The big word is the signal quality (strong, good, ok, poor or none), because that is what matters; the satellite count is underneath. `searching` means no position yet; `no data` means the GPS is not talking to the vario.

More satellites and a lower HDOP (a measure of how spread-out they are) mean better accuracy. See *Ready to fly: minimum satellites*.

<a id="adv-banner"></a>
## Banner

### Ready to fly (with GPS)
*GPS Module*

Also waits for the GPS and the landing zone.

The bar shows what is missing: `GPS not responding`, `Waiting for satellites` (with `4 / 6 satellites`), `GPS accuracy low`, `GPS position unstable`, `Vario settling`, or `Landing zone not set`. It turns green when all is well.

### Approach and Emergency banners
*GPS Module*

The bar changes colour while guidance is running.

Blue `Approach` with the current circuit leg, or red `Emergency` with your glide range. Both show even in flight.

<a id="adv-buttons"></a>
## Buttons and actions

### Push button (with GPS)
*GPS Module*

One button, four gestures, with a click on every press.

*Single press*: **Status**: your height, the landing zone (clock position and distance) and the wind. It never starts or cancels anything. *Double press*: start landing approach (double press again to cancel). *Hold* for 1.5 s: start emergency glide (hold again to cancel); a rising tone at 0.8 s says "keep holding", and letting go before 1.5 s does nothing. *Triple press*: mute or unmute the beeps.

*Five presses, then five more and a 2 s hold* (on the ground only): the **factory reset**. The first five give the instruction "To restore factory settings, press the button 5 times, and then hold it down for 2 seconds"; after the next five and a sixth press held for 2 s you hear "Restoring factory settings", every setting (Wi-Fi names and passwords included) goes back to its default and the vario restarts. Letting go early, a long press while counting, 8 s between presses, 30 s with nothing done, or taking off: "Factory reset cancelled", nothing changes. The clicks do nothing else meanwhile. The triple press now waits 0.6 s after the last click (as the single and double always did) so that five clicks can be told from three.

Starting guidance is the deliberate gesture so that an accidental touch can only ever tell you something. (Earlier versions used a single press for the approach, a double press for the emergency and a long press to mute.) A single press is spoken about 0.6 s after you let go, the time the vario waits for a second press; the gap between the clicks of a double or triple press can be up to 0.6 s. An approach press while emergency guidance is running does nothing; starting an emergency cancels any approach.

### Landing support / Emergency support (page buttons)
*GPS Module*

The same as the double press and the hold.

Tap to start, tap again to stop. The button lights up while active.

### Use current position (Settings → Landing zone)
*GPS Module*

Makes the spot where you are standing the landing zone. It is a button in the *Landing zone* settings, under *Elevation*.

Walk to the middle of the field you want to land in and tap it; you hear "Landing zone set" and *Latitude*, *Longitude* and *Elevation* are filled in from the GPS. It switches *Landing zone* to *Manual*, so it stays the LZ until you change it. Without a GPS fix a short message says "No GPS fix" and nothing changes.

To go back to using your takeoff point as the landing zone, set *Landing zone* to *Takeoff point* in the same settings (do it after a trip to a different field).

<a id="adv-guidance"></a>
## Guidance

### Landing approach
*GPS Module*

Talks you around a landing circuit to the landing zone.

Double press the button (or tap **Landing support**) near the end of your flight. You hear "Landing approach, circuit start, 2 o'clock, 600 metres". Head that way. At each corner you hear "Turn crosswind now", "Turn left now" and so on. On final you hear "Too high" or "Too low" against the path to the LZ. If you drift off the leg you hear "Steer left" / "Steer right". Double pressing again cancels it.

The circuit is built around the LZ: upwind and final are flown into the wind along the same line, upwind passing over the LZ.

```
                 wind blows from this side
                            |
                            v
      +<----- crosswind -------+
      |                        ^
      |                        |  upwind
      | downwind               X  LZ
      |                        ^
      v                        |  final
      +------- base ---------->+  <- circuit start is near here
                                     (left-hand circuit shown)
```

Stages: (1) to circuit start, with clock-position updates (12 o'clock is straight ahead) and "Descend to 400 feet" if you are high; (2) upwind, turning into wind if needed; (3) crosswind: you choose which way to turn and the vario follows your choice (or fix it in the settings); (4) downwind; (5) base: the turn point is recalculated all the time from your height so that an engine-off glide along base and final lands on the LZ - if you are high the downwind leg is extended, if you are low you hear "Too low"; (6) final. Guidance ends when you land, pass the LZ, or cancel.

### Emergency glide
*GPS Module*

Tells you whether you can glide to the landing zone, and steers you there.

Hold the button for 1.5 seconds (or tap **Emergency support**) if the engine stops. You hear your glide range, the LZ as a clock position and distance, and "Cannot reach landing zone" if it is beyond your range. Then "On course" once you point at the LZ, or "Landing zone, 10 o'clock" if you wander off, and the distance every 30 seconds.

The range comes from your height, the *Glide ratio (engine off)*, and the *Trim airspeed*, adjusted for the estimated wind (a headwind shortens it).

<a id="adv-sounds"></a>
## Sounds you hear

### "GPS fix"
*GPS Module*

Said once per power-up, when the GPS fix is good enough (at least the *Ready to fly* satellites and accuracy) and has stayed that way for *Announce "GPS fix" after the fix has held for* (10 s). A fix whose satellite count flickers around the limit is not announced until it has settled, and it is not announced again later.

### "No GPS"
*GPS Module*

Said if the GPS position is lost for 5 seconds in flight.

Height and vario carry on from the barometer, but speed, wind and guidance are unavailable until the fix returns.

### Takeoff and landing calls
*GPS Module*

With a GPS, takeoff is spotted from speed.

You hear "Take off" when you have been running at takeoff speed for a few seconds and climbed a little.

<a id="adv-settings-units-and-audio"></a>
## Settings: Units and Audio

### Distance (unit)
*GPS Module*

Metres (and kilometres) or feet (and miles).

Distances to the landing zone and in guidance are spoken and shown in this unit. Default: Metres / km.

### Speed (unit)
*GPS Module*

Kilometres per hour, miles per hour or knots, for the page.

Choose the one you think in; the Ground speed tile follows it. Takeoff and landing speeds are typed in this unit. Default: km/h.

<a id="adv-settings-takeoff-and-landing"></a>
## Settings: Takeoff and landing

*GPS Module*

### Takeoff ground speed
The speed at which the vario starts to think you are taking off.

For example, at 15 km/h, your takeoff run has to exceed that. Default: 5 km/h. The speed only counts from a good GPS fix whose position moves with it, and a takeoff also needs the barometer to show the height gain.

### Takeoff speed held for
How long that speed must be kept.

For example, at 5 s, a quick sprint does not count; a proper run does. Default: 3 s.

### Takeoff height gain
How much you must also climb, as well as the speed.

For example, at 10 ft (3 m), "Take off" is announced once you have held takeoff speed and risen that far. Default: 10 ft.

### Landed by ground speed
The ground speed below which you count as stopped, so you have landed.

For example, at 5 km/h, walking pace or slower. Default: 5 km/h.

With a good GPS fix, landing is declared when your ground speed stays below this for *Landed after* seconds (shown in Part 1; it is half the time needed without a GPS speed). A weak fix (few satellites or poor accuracy) is not used for the speed: the vario falls back on the barometer and your height, as with no GPS (see *Counts as near the ground below*), so a weak fix in flight no longer ends the flight.

<a id="adv-settings-glide"></a>
## Settings: Glide

*GPS Module*

### Glide ratio tile: average over / second average over
The two time windows for the Glide ratio tile.

The big number averages over the first (default 1 s), the small one over the second (default 20 s). Make the first 3 to 5 s for a calmer number in turbulence. Allowed: 1 to 10 s and 10 to 120 s.

### Glide ratio (engine off)
How far your wing glides, with the engine off, for each unit of height.

A typical paraglider-style wing is about 5 to 8 :1 with a paramotor and the engine off. Enter what you know; it is used for the emergency glide range and the landing approach. Default: 6:1.

If you are not sure, measure it: glide with the engine off in still air and read the Glide ratio tile, or use a lower figure to be safe.

### Trim airspeed (engine off)
Your wing's speed through the air with the engine off.

For many wings this is about 38 km/h. It is used with the glide ratio and the wind to work out the glide range. Default: 38 km/h.

Once the vario has measured the wind by circling, it replaces this with the measured airspeed.

### Glide safety margin (landing and emergency)
Plans with this much less glide than the ratio in use, so the landing approach turns earlier and the emergency range is shorter. Allowed: 0 to 40 %. Default: 0 %. Try 10 to 20 % for a cushion.

### Use the glide measured in flight (engine off)
Off by default. When on, the landing approach and emergency range use the glide the vario has measured in this flight instead of the setting. It needs the microphone (to know the engine is off), a wind measured by circling, and about a minute of steady engine-off descent; until then the setting is used. It stays within 70 to 130 % of the setting.

<a id="adv-settings-landing-zone"></a>
## Settings: Landing zone

*GPS Module*

### Landing zone (mode)
Where the landing zone comes from: your takeoff point, or a place you set.

*Takeoff point* captures the spot automatically before each takeoff. *Manual* uses the position stored below. Default: Takeoff point.

### Latitude / Longitude / Elevation
The stored position and height of the manual landing zone.

Easiest is to stand on the field and tap *Use current position*, which fills all three in. Typing them is only needed if you know the coordinates.

<a id="adv-settings-landing-approach"></a>
## Settings: Landing approach

*GPS Module*

These settings shape the landing circuit.

### Circuit direction
Left-hand or right-hand circuit, or your choice on the day.

*Pilot's choice* lets you pick at the first turn. *Left hand* or *Right hand* fixes it, for example to match the field's rule. Default: Pilot's choice.

### Circuit height
The height at which you should be flying the circuit.

For example, at 500 ft, if you arrive far above it you hear "Descend to 500 feet". Default: 500 ft (152 m).

### Upwind leg / Crosswind leg / Downwind leg (target)
How long each leg of the circuit is.

Defaults are 120 m each. The crosswind figure is also the length of the base leg; the downwind leg is made longer automatically if you are high. In a strong wind the upwind and the crosswind / base legs are shortened automatically, down to about a third.

### Start final at
The height you want to have when you turn onto final.

For example, at 50 ft (15 m) you should be that high as you start the last straight approach. Default: 50 ft (15 m).

### Minimum final length
The shortest final approach the vario will plan.

A minimum of 100 m keeps a little straight run before touchdown. It is shortened automatically in a strong headwind, down to about a third. Default: 100 m.

### Circuit start capture radius
How close to the start point counts as "arrived".

For example, at 80 m, once you are within 80 m of the circuit start the vario moves on to the upwind leg. Default: 80 m.

### Call turns early by
Warns you of a turn a moment before the corner.

For example, at 3 s you hear "Turn left now" 3 seconds before you reach the corner, giving time to react and start the turn. Default: 3 s.

This is the lead used for the first two turns of a landing support circuit. If *Learn how fast I turn* (below) is on, the vario then replaces it with what it has measured of you.

### Learn how fast I turn from the first two turns
Landing support times the first two turns of the circuit (from "Turn now" until your track is within 20° of the new leg) and works out how long you take to start turning and how fast you turn. A pilot who takes 2 s to react and turns a quarter circle in 6 s needs about 2 + 57.3 ÷ 15 = 6 s of warning; one who takes 20 s needs about 3 + 57.3 ÷ 4.5 = 16 s. From the third turn (the base turn) on, the turns are called early by that learned time instead of *Call turns early by*. The learned time is limited to 2 to 25 s, is forgotten when landing support is cancelled, and each turn that cannot be trusted (turned the wrong way, under 60°, not completed within a minute, a GPS track that jumped to the new leg at once, or one too quick to be measured) is simply not used; with fewer than two good measurements the setting is used. Default: on. Switch it off to always use *Call turns early by*.

### Off-heading warning
How far off a leg's heading you may drift before being told.

For example, at 30°, "Steer left" or "Steer right" is said if you are off by more than 30° for a few seconds. It is also the limit used in emergency glide. Default: 30°.

### Guidance update every
How often distance and direction are repeated on the way to the circuit start.

For example, at 20 s you hear it every 20 s (sooner if you are well off course). Default: 20 s.

<a id="adv-safe-area"></a>
## Areas

*GPS Module*

Areas are places on the map that the vario knows about: **safe** areas, which you want to stay inside (your flying field), and **restricted** areas, which you want to keep out of. You draw each one on the **Map** tab. In flight the vario warns you when you leave a safe area, and before you enter a restricted one.

**Drawing an area.** Open the **Map** tab and tap **New area**. Tap the map to add each corner (at least 3, at most 24). The arrow shows your track (a dot when you are still). In flight the map follows you by itself from takeoff; dragging the map stops it, and opening the Map tab again follows you again. Without a map you can still open **Paste corners** and paste a list of latitude, longitude pairs, or the coordinates from a site such as geojson.io. Give the area a name, choose its **Type** and **Warn me** distance, and tap **Save area**.

Every corner is listed under the map, in the order they join up. Tap a corner's position to centre the map on it, use the arrows to move it up or down the list (the first has no up arrow, the last no down arrow), or **Delete** it. You can also drag a numbered corner on the map.

You can keep up to 25 areas, with about 180 corners in all. In the list of areas tick or untick one to switch it on or off (an area that is on gives its warnings in flight, one that is off gives none), or tap **Edit**, **Copy** (a copy to change, for a neighbouring field) or **Delete**. When the tab opens, the map zooms to show all your areas. The layers button on the map switches between a street map and a satellite picture. The map comes from the internet, so the phone needs mobile data (or another Wi-Fi) when you set an area up. Flying needs no internet: the areas are stored on the vario.

**Type.** Safe areas are drawn green on the map and in the list, restricted areas red; a switched-off area is grey. An area is flat: it applies at every height.

**Warn me.** Each area has its own warning distance:
- **Safe area, 0 (the default):** you are told only when you leave it. A larger distance also tells you when you are that close to an edge from inside, without saying which way to turn.
- **Restricted area, 500 m (the default):** you are warned when your track would take you into it within that distance, and told which way to turn. With 0 you are warned only once you are inside.

The map shows the distance as a dotted line in the area's colour: that far outside a restricted area, that far inside a safe one. For a restricted area it is a guide, since the warning depends on your track. It is left out where it would not fit (an area narrower than the distance).

If you change the type while setting up a new area, the distance changes to that type's default (until you have typed your own).

**What you hear** (while flying):
- **"You have left the safe area."** You are outside every safe area. It is said once, then **"Outside the safe area"** is repeated while you stay outside. No directions are given.
- **"Back in the safe area."** You are inside again.
- **"Safe area edge, 150 metres."** Only when you set a warning distance for a safe area, and you are closer to its edge than that.
- **"Restricted area, 400 metres. Turn right to 2 o'clock."** Your track would take you into a restricted area within its warning distance. The turn is the smallest one that keeps you out; it is repeated while it applies.
- **"You are in a restricted area. Turn left to 9 o'clock."** You are inside one. The turn is towards its nearest edge.

A position is only believed to be on the other side of an edge after about a second, so GPS noise on the edge does not make it chatter. Landing approach and emergency glide calls take priority: the areas stay quiet during them. The names you type are shown on the page only; they are not spoken. A vario whose voice clips have not been updated uses tones, and "Turn right now" instead of "Turn right to".

The status line on the tab shows whether you are inside or outside a safe area and how far from its edge, and whether a restricted area is ahead.

*Areas settings*

### Repeat that warning every
How often "Outside the safe area" (or the edge warning) is repeated while it applies. Default: 20 s.

### Repeat a restricted-area warning every
How often a restricted-area warning that still applies is repeated. Default: 10 s.

The areas are a file on the vario's storage. Reinstalling the voice clips (which erases the storage) or the storage image removes them; draw them again.

<a id="adv-settings-emergency"></a>
## Settings: Emergency

*GPS Module*

### Distance update every
How often the distance to the landing zone is repeated.

The default is every 30 s. Shorter gives more frequent calls but more talking. Default: 30 s.

### On-course tolerance
How close to straight at the LZ counts as "On course".

For example, at 15°, when you point within 15° of the LZ you hear "On course". Default: 15°.

<a id="adv-settings-wind"></a>
## Settings: Wind

*GPS Module*

### Use manual wind (overrides estimate)
Tells the vario the wind instead of letting it guess.

Turn on if the windsock shows something different from the estimate. Default: Off.

### Wind from / Wind speed
The wind you enter when manual wind is on.

"Wind from" is the direction the wind comes from: a westerly is 270°. Wind speed is in your speed unit. Used only while *Use manual wind* is on.

### Show the wind direction at or above
Below this speed the Wind tile gives the figure only: no windsock and no direction, as there is nothing useful to look at in a calm.

In your speed unit. Default: 0.4 km/h.

<a id="adv-settings-gps-start"></a>
## Settings: GPS start

Help the GPS find its position sooner after power-up.

### Start latitude / longitude
Where you usually switch the vario on. It is told to the GPS as a rough starting position (about 10 km is enough, so a place to 0.1° will do). **Use current location** fills both from the vario's own GPS once it has a strong lock.

### Satellite orbits (u-blox AssistNow)
Gives the GPS the satellite orbits ahead of time, which shortens the first fix. It is free for one receiver. u-blox does not let a web page read its replies, so the page goes through a small relay you set up once (tools/assistnow-relay, a free Cloudflare Worker; its README has the steps).
1. Create a free account on the Thingstream portal (portal.thingstream.io), then Services, ZTP, Device Profiles, Create Profile: type AssistNow, chip OTHER, profile type Evaluation. Copy its token.
2. Enter the relay's address and the token in the settings here, and press **Get satellite data now** (phone connected to the vario, with internet). The page registers the GPS and fills in the **chipcode**, then fetches **Days of satellite orbits** (default 3) and stores them in the vario.
3. From then on the page fetches new orbits by itself when it opens, if the stored ones are more than 5 days old.

At power-up the GPS is given the orbits as soon as the page has given it the time, so open the page before you take off. Nothing is fetched in flight.

<a id="adv-settings-logging"></a>
## Settings: Logging

*GPS Module*

### Record IGC flight logs
Records each flight to a file you can download.

From takeoff to landing the vario saves a track you can open in the usual flight-analysis sites, for example igcviewer.bgaladder.net. Download them on the Logs & system tab. Default: On.

The oldest logs are deleted automatically if the memory gets short.

The **Replay** button next to a log plays it back on the Flight screen. A map (it needs internet on the phone) shows the track coloured by height above ground, from blue (low) to red (high), with your areas (restricted ones red, safe ones green) and the aircraft, with the speed and height above ground at that moment shown over the map. With a free OpenAIP key in Settings (Areas), the replay map and the Map tab can also show airspace from OpenAIP as an overlay. Under the tiles are the volume chart and the engine RPM chart, each with a line at the point being replayed.

### IGC pressure altitude referenced to GPS
Keeps the logged height from showing odd negative values.

Leave it on. Turn it off only if you specifically need the true standard-pressure altitude, which can be negative on a high-pressure day and makes some viewers complain. Default: On.

### Restart if free memory stays below
A last-resort safety net: if the vario's free memory stays low, it saves the flight and restarts itself instead of crashing later.

It should never act in normal use. It only counts memory that stays low for the time set in *... for this long* (default 30 s), never a brief dip, and in flight it waits until memory is half as low. A flight is resumed after the restart, as after any restart in the air. It never acts in the first five minutes after a start, so it cannot restart in a loop. 0 turns it off. Default: 12 kB.

### Keep this much track before takeoff
Includes the last few seconds before takeoff in the log.

For example, at 30 s the file starts 30 seconds before takeoff, so the start of your run is not missing. It is kept in memory (not written to storage) until takeoff. 0 turns it off. Default: 20 s.

### Pilot name / Wing / motor
Text written into the header of each log.

Type your name and, for example, "Paramotor" or the wing and motor you fly. Default: blank and Paramotor.
