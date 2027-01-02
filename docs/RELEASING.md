# Releasing from GitHub

1. Commit the change, with `docs/RELEASE_NOTES_vN.N.N.md`.
2. Tag it and push both:

```bash
git tag -a vN.N.N -m "vN.N.N"
git push origin main vN.N.N
```

GitHub tests and builds it, adds the firmware to `firmware/` and publishes the release. Install it from the vario's page.
Run `git pull` before the next change, as GitHub has added a commit.

A tag without release notes is only built and tested. Every pull request is built and tested too.

A release holds only the firmware. The web page (`/index.html` on the vario) is installed from a computer with
`python tools/upload_web.py`, so the phone's *Check for updates* does **not** update it. Say so in the release notes
whenever `src/comms/WebPage.h` changed, and for varios coming from v1.21.27 or earlier, which have no page file at all.
