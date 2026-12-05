# ParaVario v1.21.15

Release tag `v1.21.15`, built as the `release` PlatformIO environment.
Changes since `v1.21.14`. From a flight log of 5 December; not yet flown with this version, and the HIL tests are not run.

## Height above ground
- Height above ground now comes from the barometer alone, against the pressure at the ground before take-off. It used the GPS height to set the datum, and in the flight log the GPS height was between 60 m below and 52 m above the barometer's, which made the height (and the calls and tiles that follow it) wrong by tens of metres.
- The replay of a log works its ground level out the same way (before, the ground was the GPS height of the log, 28 m off in that flight).

## Watch
- Above 100 ft (30 m with metres) the height goes to the watch to the nearest 5 ft (2 m), so the figure does not jitter.

## Volume
- New setting *Highest volume with background noise* (default 70 %). In that flight the engine noise sat above the full-volume level for most of it, so the volumes went to about 100 % from a setting of 5 %. The rise now stops at this value.

## Replay
- A map shows the track coloured by height above ground, the areas (restricted ones red, safe ones green) and the aircraft as it flies. It needs internet on the phone.
- The volume chart moved down the page, below the tiles, and an engine RPM chart is under it.
