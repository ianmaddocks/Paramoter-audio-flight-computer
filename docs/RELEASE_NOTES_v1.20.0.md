# ParaVario v1.20.0

Release tag `v1.20.0`, built as the `release` PlatformIO environment: about 1.46 MB.
Changes since `v1.19.11`. Nothing new here has been flown, and the full test run has not been done.

## Watch
- A Bluetooth service for the ParaWatch Apple Watch app: height above ground, climb, wind and ground speed, and vario audio on or off. Not yet tried with a watch. Setting: Bluetooth > Watch data rate.

## Battery
- Minutes left and percentage from a measured discharge curve, learned from each run to flat.
- Charging shown from the voltage; the tile rounds minutes and percentage.

## Bluetooth, GPS and buttons
- Position is only sent over Bluetooth from a confirmed fix.
- No ground speed or false takeoff from GPS noise while still.
- Vario button on the page: Auto (default), Off, On.

## Known issues
- Sending an update to the vario can stall and drop part-way; the page then sends it again by itself.
