# ParaVario v1.21.13

Release tag `v1.21.13`, built as the `release` PlatformIO environment.
Changes since `v1.21.12`. Not yet tried on a vario or with a watch; the HIL tests were changed to match and not run.

## One Volume
- *Speech volume* is now **Volume**, and *Vario volume* is now **Vario volume (% of Volume)**, 0 to 120 %. The beeps follow the Volume, so the + and - of the page's Volume tile and the watch bezel change both together.
- At the update the old vario volume becomes a percentage of the speech volume (10 against 15 becomes 67 %). Nothing sounds different until the Volume is changed.
- Background noise still raises the speech and the beeps towards 100 %, each from its own setting.
- The Volume tile shows the volume now applied (large), the *Adj. factor* (the boost from noise, ×1.0 for none) and the *Volume setting*.
- The watch is sent the Volume.
