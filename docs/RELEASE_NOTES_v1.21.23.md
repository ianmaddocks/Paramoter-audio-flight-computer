# ParaVario v1.21.23

Release tag `v1.21.23`, built as the `release` PlatformIO environment.
Changes since `v1.21.22`.

## Glide
- **Glide safety margin (landing and emergency)** (Settings, Glide; 0 to 40 %, default 0 %): the landing approach and the emergency range plan with this much less glide than the ratio in use, so the approach turns earlier and the emergency range is shorter. Try 10 to 20 % for a cushion.
- **Use the glide measured in flight (engine off)** (Settings, Glide; off by default): the approach and the emergency range use the still-air glide the vario has measured in this flight instead of the setting. It needs the microphone (to know the engine is off), a wind measured by circling, and about a minute of steady engine-off descent (sinking 0.4 to 3 m/s); until then the setting is used. The measured value stays within 70 to 130 % of the setting, and nothing is carried over to the next flight.

## Start position
- **Use current location** (Settings, GPS start) now uses only the vario's own GPS, and needs a strong lock. The phone's location is no longer tried: a browser does not give it to a page opened over plain http, so it only gave an error. Without a strong lock the button says so; the start latitude and longitude can still be typed in.
