# ParaVario v1.21.22

Release tag `v1.21.22`, built as the `release` PlatformIO environment.
Changes since `v1.21.20`.

## Watch
- The packet sent to the watch now says whether a GPS module is fitted and whether it has a fix (two new flag bits, 64 and 128). The ParaWatch app can show "GPS not locked" when a module is fitted and has no fix; nothing shows on a Basic vario. Older watch app versions ignore the new bits.

## Replay map
- The height above ground (AGL) under the speed on the replay map is no longer hidden by the map's attribution text on a phone: the attribution is smaller, kept to the right of the map, and the readout sits above it.

## Height above ground and the GPS
- **AGL zero at power-up:** height above ground is zero from the moment the barometer first reads, instead of waiting until the vario is judged to be standing still.
- **Reset LZ** (Settings, Landing zone, next to *Use current position*): the ground is here, so height above ground starts again at zero, and the automatic landing zone moves to this position when there is a fix. A manual landing zone keeps its place and takes this height as its elevation. Not available while flying.
- **Phone time to the GPS:** the page sends the phone's date and time to the vario when it opens. The vario sets its own clock and tells the GPS module the time, which helps it find satellites sooner.
- **Starting position:** new settings *Start latitude / longitude* (GPS start), default 51.7945704, 0.9257960, are sent to the GPS module as a rough position (about 10 km) whenever it is configured at power-up.
- **Use current location** (Settings, GPS start): one button that fills the start latitude and longitude. When the vario's GPS has a strong lock (enough satellites, good accuracy, steady) it uses the vario's own position; otherwise it asks the phone. Browsers only give a page the phone's location over https, so from the vario's plain http address the phone route will say it is not available. The start position is sent to the GPS module at the next power-up.

## Time from the phone or the watch, and the flight log
- **The watch can give the time:** a new watch command (3, then the UTC seconds as 4 bytes, little-endian) sets the vario's clock, as the page does when it opens on the phone. The ParaWatch app has to send it.
- **The whole flight is logged even when the time arrives late.** If the vario takes off before it has a time (the GPS has not found it, and no phone or watch gave it), the samples are kept in a small temporary file with the vario's own clock. When the time arrives, from the GPS, the phone or the watch, the log is written with every sample's time worked out backwards, so it starts at takeoff (with the history before it). Until the first fix the records are no-GPS records at the start position. The 5-second detail lines (wind, battery) and the spoken-call lines of that early part are not in the log. If the time never comes, for example no GPS reception all flight and no phone or watch, nothing is logged and the temporary file is deleted on landing.
