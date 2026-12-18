# ParaVario v1.21.27

Release tag `v1.21.27`, built as the `release` PlatformIO environment.
Changes since `v1.21.26`.

## AssistNow
- **No button, no relay address, no chipcode on the page.** The relay address is built in, and the chipcode is kept but no longer shown. Entering the **u-blox AssistNow token** (Settings, GPS start) is all that is needed: the page registers the GPS and fetches the orbits by itself.
- **When it fetches:** when the page opens and when the token is entered, if there are no orbits or the stored ones are about to run out (a day before the last of the *Days of satellite orbits*). A failed fetch is tried again after 30 s, up to three times. Never in flight.
- **Last loaded:** the line under the settings shows when the orbits were last loaded and their size, or why the last fetch failed.
