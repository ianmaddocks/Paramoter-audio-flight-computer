# ParaVario v1.21.4

Release tag `v1.21.4`, built as the `release` PlatformIO environment.
Changes since `v1.21.3`. Not yet tried on a vario.

## Voice clips
- The voice pack now carries a version number, and the firmware knows the version it needs. When the pack in the vario is older (or missing), the page installs the right one from GitHub by itself, with mobile data on. This replaces the size comparison of v1.21.3.
- Every vario with a pack from before this release gets the new one once, then restarts.
- For the maker: when clips change, raise `kRequiredVersion` in `src/audio/VoicePack.h` and run `python tools/make_voice.py`. The GitHub build fails if `data/voice.pak` does not match (`tools/check_voice.py`).
