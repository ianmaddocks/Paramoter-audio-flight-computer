# ParaVario v1.21.20

Release tag `v1.21.20`, built as the `release` PlatformIO environment.
Changes since `v1.21.19`. The replay part was checked in a browser with a test log; not yet flown.

## Volume
- The default for "Highest volume with background noise" is 50 % (was 70 %). With the noise levels of the 5 Dec flight and a Volume setting of 5 %, the average applied volume works out at about 36 % (it was about 70 % before the cap, about 50 % at 70 %). A saved value is kept.

## Speech and engine RPM
- The flight log now notes each spoken call (a `LXPVSAY` line: priority and the clips said). The replay shows a tick for each call under the engine RPM chart and the latest calls by name, so "too many communications" can be traced to the calls that cause it.
- Why: in the 5 Dec log the RPM sits at one value for many seconds, which is the reading being held while the vario speaks (up to 15 s), and then falls to 0 when the hold runs out. Fewer or shorter calls therefore also give a truer RPM.
