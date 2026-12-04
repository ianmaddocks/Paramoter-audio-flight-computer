# ParaVario v1.21.9

Release tag `v1.21.9`, built as the `release` PlatformIO environment.
Changes since `v1.21.8`. Not yet tried on a phone.

## Web page stays upright
- The vario's page asks the phone to stay in portrait when it is turned. It locks the orientation while in full screen (the **Full screen** button) and in a home-screen copy, where the browser allows it, and a new web app manifest (`/manifest.webmanifest`) asks for portrait too.
- Android Chrome honours this. iPhone Safari ignores orientation locks: use the phone's own rotation lock there.
