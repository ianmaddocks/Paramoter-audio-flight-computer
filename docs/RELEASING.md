# Releasing from GitHub

1. Commit the change, with `docs/RELEASE_NOTES_vN.N.N.md`.
2. Tag it and push both:

```bash
git tag -a vN.N.N -m "vN.N.N"
git push origin main vN.N.N
```

GitHub tests and builds it, adds the firmware to `firmware/` and publishes the release. Install it from the vario's page.
Run `git pull` before the next change, as GitHub has added a commit.

A tag without release notes is only built and tested.
