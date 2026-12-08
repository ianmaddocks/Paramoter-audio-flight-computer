# v1.21.25

- **Fetch AssistNow** (Settings, GPS start): the page asks u-blox for satellite orbit data over the phone's internet and passes it to the GPS to speed up the first fix. It needs a registered AssistNow chipcode, entered in the new "u-blox AssistNow chipcode" setting.
- **Untested**: it needs the phone to reach the internet while connected to the vario, and u-blox may not allow browsers to read the reply (CORS). The page says so if it fails.
