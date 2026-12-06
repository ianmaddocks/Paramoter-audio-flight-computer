# ParaVario v1.21.18

Release tag `v1.21.18`, built as the `release` PlatformIO environment.
Changes since `v1.21.17`. Not yet tried on the bench or in the air.

## Firmware Update
- The vario now gives up looking for the maintenance network after 5 s instead of 30 s (setting Firmware Update: Stop looking after). A vario that has saved its own value for this setting keeps it: set it to 5 there.
