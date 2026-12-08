# ParaVario v1.21.24

Release tag `v1.21.24`, built as the `release` PlatformIO environment.
Changes since `v1.21.23`.

## Reset LZ
- **Reset LZ** is now also a button in the **Actions** card on the main Flight screen (on the ground), next to Status and Vario: height above ground starts again at zero where the vario is, and the automatic landing zone moves there when there is a GPS fix. It is still in Settings, Advanced settings, Landing zone, beside *Use current position*. Not available while flying.

## Releases
- A release can now be started by hand from GitHub (Actions, `firmware`, Run workflow, with a version such as `v1.21.24`): the workflow makes the tag, builds, adds the firmware file and publishes the release. Pushing a tag from a computer still works as before.
