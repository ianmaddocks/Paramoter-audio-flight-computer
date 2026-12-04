# ParaVario v1.21.8

Release tag `v1.21.8`, built as the `release` PlatformIO environment.
Changes since `v1.21.7`. Not yet tried on a vario with a GPS.

## Wind
- The wind direction and windsock are shown from 0.4 (in the speed unit you chose) upwards; below that the Wind tile gives the figure only. This replaces "shows as 0" of v1.21.7.
- New setting *Show the wind direction at or above* under *Wind*. It is stored in m/s, so changing the speed unit later keeps the same speed (0.4 km/h becomes 0.2 knots).
