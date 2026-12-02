#pragma once
#include <FS.h>

// All the voice clips in ONE file, /voice.pak, instead of one file per clip. The filesystem stores every file in whole 4 kB
// blocks, so 95 clips of about 6 kB each used 800 kB of the 1 MB for 593 kB of sound; in one file they use 598 kB, and the 200 kB
// saved is room for flight logs. (The clips are also stored at 11 kHz now, about 410 kB: see Resample.h.)
//
// The file is "PVP1" followed by records: 20 bytes of clip name (padded with zeros), a 4 byte little-endian size, then that many
// bytes of clip (the same "IMA1" ADPCM data the clips always had). Records are only ever added at the end, so a pack that was
// only half written can be told (the last record is short) and is simply started again.
//
// A vario that still has the old /v/<name>.adp files packs them itself at the first start with this firmware (migrate()):
// each clip is copied into the pack and its old file deleted, one at a time, so it never needs room for both.
namespace voicepack {

// Reads the index of /voice.pak (a few kilobytes of RAM). True when the pack holds clips.
bool begin();

// Opens the pack with `f` at the first byte of the named clip. False when the clip is not in the pack.
bool open(const char* name, File& f);

// The pack version this firmware needs. Raise it whenever a clip is added or changed, then run tools/make_voice.py (which writes
// this number into the pack, as the record "_version") and commit data/voice.pak with it: tools/check_voice.py, run by the GitHub
// build, fails when the two differ. The vario's page installs the pack from GitHub when the version in the vario is lower.
constexpr uint32_t kRequiredVersion = 1;

// What begin() last read: the clips in the pack, its version (0: an old pack without one, or none) and the size of the file (0: no pack).
int clips();
uint32_t version();
uint32_t bytes();

// True when the file at `path` is a whole pack: "PVP1", then records that end exactly at the end of the file.
bool valid(const char* path);

// Packs old /v/*.adp files into the pack, deleting each after it is stored. Does nothing when there are none.
void migrate();

}  // namespace voicepack
