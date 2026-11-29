# ParaVario v1.21.0

Release tag `v1.21.0`, built as the `release` PlatformIO environment: about 1.40 MB.
Changes since `v1.20.0`. Nothing new here has been flown, and the full test run has not been done.

## Watch
- The watch service now sends the direction to the landing zone (not within 20 m of it), for the ParaWatch rim marker. FlyGaggle's feed is unchanged.
- A host test for the watch packet (not part of the firmware; not yet run).
- ParaWatch now also runs on Samsung Galaxy / Wear OS watches. Not yet tried with a watch.

## Known issues
- Sending an update to the vario can stall and drop part-way; the page then sends it again by itself.
