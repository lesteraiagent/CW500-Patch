[繁體中文](README.md) · [简体中文](README.zh-CN.md) · **English**

# CW500 Dual Camera Patch 1.6

Watch four feeds from two Xiaomi CW500 cameras in IMI Camera. Replay an SD card recording in any tile while the others stay live.

**IMI Camera 1.7.9.2 · Windows x86** · Unofficial research for personal, noncommercial use

[GitHub Pages](https://lesteraiagent.github.io/CW500-Patch/en.html) · [Releases · v1.6](https://github.com/lesteraiagent/CW500-Patch/releases/tag/v1.6) · [Build and restore](https://lesteraiagent.github.io/CW500-Patch/en.html#guide) · [License](LICENSE.md)

## [▶ Watch the demo · 1:50](https://lesteraiagent.github.io/CW500-Patch/en.html#demo)

[![Watch the demo · 1:50](docs/media/dual.jpg)](https://lesteraiagent.github.io/CW500-Patch/en.html#demo)

Select the cover to watch the English-captioned demo on GitHub Pages. It includes camera audio with some waits shortened.

Watch the tree and wall in the lower left tile. The lens pans right and back. Later, the SD recording shows the same movement while the upper two tiles stay live.

> **Privacy edits**  For privacy, solid masks cover the account, room and device names, and parts of the date display. We blurred indoor parcel labels, boxes and other belongings, as well as neighboring buildings, equipment on the wall and part of the street. Lens labels, times, controls and timelines remain visible. The blur was added during editing and does not reflect camera quality.

## Why I built this

When I first tried to use my Xiaomi CW500 Dual cameras with the original IMI Camera app on Windows, the app didn’t recognize them. After I manually adjusted the settings, I could see the feed from the pan-and-tilt (PTZ) lens, but the fixed lens was still missing. I started working on the CW500 patch so I could keep the familiar controls, see both feeds in one window, and play back each lens’s SD card recordings independently.

Version 1.6 puts each camera on its own row. Hover over a tile to reveal its controls. Drag its timeline to play an SD recording. Select Live (实时) to return to the current feed.

## Screenshots

[![Four feeds in IMI Camera, one camera per row](docs/media/live.jpg)](docs/media/live.jpg)

Four feeds in IMI Camera, one camera per row

[![Direction controls on the lower left tile](docs/media/ptz.jpg)](docs/media/ptz.jpg)

Direction controls on the lower left tile

[![Full-size PTZ view with a seek to 13:46:12](docs/media/seek.jpg)](docs/media/seek.jpg)

Full-size PTZ view with a seek to 13:46:12

## Build and restore

For the release ZIP, start with the README.md inside the archive. For a full repository checkout, run the build commands from the source directory.

[source/README.md](source/README.md) · [驗證紀錄.md](source/驗證紀錄.md) · [SHA-256](docs/SHA256SUMS.txt)

## Why each lens needs a timeline

The two lenses may start files at different times and have different amounts of footage available. Each tile tracks its own recording index, playback position and media buffer. If one runs short, it can pause while the others continue.

The lenses share camera resources. Let all four live feeds settle for about 30 seconds. Start the fixed recording first and allow at least 30 seconds of steady playback before seeking on its paired PTZ tile. Only the last request is kept while waiting.

## Remote playback on four tiles

Both trials used the same Windows PC, two CW500 Dual units and hardware acceleration in IMI. I selected different intervals and started timing once all four tiles were playing. Between trials I returned all tiles to live view and waited at least two minutes.

| Trial | Observation | File changes | Rebuffers |
| --- | --- | --- | --- |
| First | 17 min 10 s | 68 | 12 |
| Second | 18 min | 70 | 8 |

Neither trial required manual reconnection. I returned each tile to live view and checked that all were muted. Time from the first recording packet to the first frame sent for display was 23.19 to 24.53 seconds. Connection and index retrieval took additional time.

The 20 rebuffer events are counted across tiles. Overlapping waits cannot be added to measure downtime for the whole window. In trial one the fixed lens on B advanced about 15 min 41 s in 17 min 10 s.

## How much does buffering help?

Two separate short trials ran for 180 seconds each. The comparison used version 1.4 for lens selection with the original IMI playback engine. Unmodified IMI cannot display all four of these feeds together. Network conditions may have varied between runs.

| Lens | Comparison progress | Video received in 1.6 | Progress in 1.6 |
| --- | --- | --- | --- |
| A PTZ | 175 s | 174.4 s | 180 s |
| A fixed | 169 s | 171.6 s | 180 s |
| B PTZ | 175 s | 168.9 s | 180 s |
| B fixed | 171 s | 167.2 s | 180 s |

The fixed lens on B delivered about 167.2 seconds of video in 180 seconds. The initial buffer covered the 12.8 second gap. If delivery stays slow, that reserve runs out. The affected tile then pauses, refills and resumes at normal speed.

Coverage was limited to two CW500s. The long tests did not cover other models, motor movement, extended outages or local recording. The motor demonstration was recorded separately.

## Version and usage

This independent, noncommercial project has no official affiliation with Xiaomi or IMILAB. The source-available archive contains build instructions, the license and per-tile results. It contains no prebuilt tool, vendor application or surveillance data.

The tool requires IMI Camera 1.7.9.2 Windows x86. Obtain the exact original legally and check your right to modify it. The tool builds a separate modified copy without the manufacturer's signature. The original installation stays in place. Consider whether you trust the copy before signing in.

The license covers only the author’s own material. Do not redistribute, sell, charge for installation or share binaries. Send only version details, reproduction steps and redacted errors. Omit account details, device IDs, raw logs and camera images. Rights holders can contact the author through the publication channel with the affected filenames and grounds for their request.
