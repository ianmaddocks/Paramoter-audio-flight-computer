# ParaVario v1.21.2

Release tag `v1.21.2`, built as the `release` PlatformIO environment.
Changes since `v1.21.1`. Not yet tried on a vario: the full test run has not been done.

## Microphone
- The vario now finds out at start-up whether a microphone is connected. Without one there is no background noise, engine RPM, automatic volume or Spectrum tab.
- New setting *Microphone* under *Audio*: Auto-detect, Always present, Not fitted (restart needed). If a microphone is wrongly judged absent, choose *Always present*.
- The test result is in the log (`MIC pin test`).

## Battery
- Minutes left and the percentage come from one measured discharge table, so they count down steadily and no longer jump.
- Off the charger the shown voltage only falls.
- The vario still learns from each full discharge (a run must end at 3.35 V or lower). The earlier learned table is dropped once.
