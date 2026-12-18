# ParaVario v1.21.26

Release tag `v1.21.26`, built as the `release` PlatformIO environment.
Changes since `v1.21.25`.

## AssistNow through a relay
- **The page's *Fetch AssistNow* did not work:** u-blox does not let a web page read its replies, and the vario has no room for a secure connection of its own. The page now goes through a small relay you own (`tools/assistnow-relay`, a free Cloudflare Worker, see its README).
- **New settings** (Settings, GPS start): *u-blox AssistNow relay address*, *u-blox AssistNow token* (from your Thingstream device profile), *Days of satellite orbits to fetch* (default 3). The *chipcode* fills itself in.
- **Get satellite data now** registers the GPS with u-blox once (through the relay), then fetches the orbits for that chipcode and stores them in the vario (up to 120 kB). Afterwards the page does it by itself when it opens, if the stored orbits are more than 5 days old; never in flight.
- **Into the GPS:** once the receiver has been given the time (the page gives it the phone's time when it opens), today's orbits are sent to it, a few messages at a time.

## Start position
- The default start latitude / longitude is now 51.8, 0.9 (about 10 km is all the GPS uses). A vario that has saved its own value keeps it.
