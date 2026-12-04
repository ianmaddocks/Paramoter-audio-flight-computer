# ParaVario v1.21.14

Release tag `v1.21.14`, built as the `release` PlatformIO environment.
Changes since `v1.21.13`. Not yet tried on a vario or with a watch.

## Vario button and settings
- The Vario button (and the watch, and three presses of the push button) now change the settings of the Vario group, and the settings show it: **Off** sets *Mute until flight*, *Climb beeps* and *Sink beeps* all off; **Auto** has the beeps on with *Mute until flight* on; **On** has the beeps on with *Mute until flight* off. Turning back on from Off restores the two beeps settings as they were before.
- The button's state is read from the settings: with both beeps off it shows Off, however they were switched off.
- Off is now kept, also over a restart (before, a restart cleared the mute). A vario left Off stays silent until switched back on.

## Names
- *Sink alarm* is now *Sink beeps*, and *Sink alarm threshold* is now *Sink threshold*, following *Climb beeps* and *Climb threshold*. The stored values carry over.
