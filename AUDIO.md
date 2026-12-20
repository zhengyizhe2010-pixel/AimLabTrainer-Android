# Courtyard · sound credits

## Version 3.00

The island adds a delayed outdoor return, a separate indoor response, stroke sounds and vest feedback. M200 uses slot 20 and keeps the pitch of the source recording. The standard build tests that slot with the existing R8 clip. The offline mixer replaces slots 0, 6, 8, 9 and 20 before signing the personal edition. Keep original user audio and signing material outside source control.

## Version 2.71

The mixer decodes the source PCM as signed little-endian 16-bit values before interpolation. The build checks left and right channel bias, RMS and overload for all eight layered cues, including private replacements when supplied. Older 2.70 builds should be updated.

Four CC0 recordings from The Free Firearm Sound Library by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney are used as edited layers in the Android mix. The sources, licensing and authors are documented in [the sound collection](https://opengameart.org/content/the-free-firearm-sound-library) and [the distributor's credits](https://github.com/euuuuuuan/fatal-funnel-public/blob/main/CREDITS.md). Source files were checked before trimming.

| Source | Original SHA-256 |
| --- | --- |
| rifle_556.mp3 | 2eb88ec445f9f16aa1390c31c55022be09a066b7c7de733c0401b09c23fa01ad |
| rifle_762.mp3 | fe6666832d7e4ae52bdb23565181a077e7afb763e9ca06ad24c18b4a58ff91a2 |
| smg_9mm.mp3 | e653d95a467177a0e6c8de2f2b682538889b5873bbb9dc06cfca5e99f6231d04 |
| shotgun_12ga.mp3 | 2deb32f2270dda854a8fd2f421855c896601577d9c8d64c0c602bdd26752187e |

FieldClips.py stores short mono excerpts only. field_mix.py renders the stereo attacks, three different environment tails and an original metal landing cue. The two parts of the pre-existing reload sound are played separately. Slot 7 remains unchanged. In the local Studio edition the same mix process is applied to the four user-supplied cue variants offline.

## Version 2.60

In the standalone build B3 and L6 use two additional edits of the CC0 sources credited below. The B3 cut has a shorter tail. L6 uses a slower resample, a filtered layer and a delayed reflection. Both receive separate stereo mixes at build time. The Unreal source reuses the two base cues. No private recordings are included in the repository.

## Version 2.50

The S5 and R8 use distinct recordings from The Free Firearm Sound Library by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney. The source recordings are offered under CC0. The game uses edited, level-matched effects with short stereo reflections. The M4, AK and P9 slots keep the 2.40 mixes in each edition.

[Original sound collection](https://opengameart.org/content/the-free-firearm-sound-library) · [Source credit and file digests](https://github.com/euuuuuuan/fatal-funnel-public/blob/main/CREDITS.md)

| Game cue | Source file | SHA-256 |
| --- | --- | --- |
| S5 | smg_9mm.mp3 | e653d95a467177a0e6c8de2f2b682538889b5873bbb9dc06cfca5e99f6231d04 |
| R8 | rifle_762.mp3 | fe6666832d7e4ae52bdb23565181a077e7afb763e9ca06ad24c18b4a58ff91a2 |

## Version 2.40

The public build uses the 2.37 effect bank in its four rifle slots. The offline mixer accepts two stereo one-shot cues per rifle without sending recordings or private signing material to CI. The P9 and load recordings are unchanged. The local edition uses its supplied clips in the rifle slots.

## Versions 2.3 and 2.37

In the 2.37 Android preview, the three effect mixes retain a mono-compatible direct signal. The build adds filtered courtyard reflections with distinct left/right arrival times, a short mechanical layer from the load recording and a diffuse stereo decay. Pitch varies slightly per shot. Audio is rendered locally with no network connection.

Gunshot, Gunshot echo, Automatic machine gunfire and Gun magazine load courtesy of [elevenlabs.io](https://elevenlabs.io/zh/sound-effects/gunshot). These effects were cut, layered and level-matched as short in-game cues. Attribution is displayed in the equipment menu. The original downloads are not included. Plate responses and interface cues are generated separately.

| In-game cue | ElevenLabs source | Original MP3 SHA-256 |
| --- | --- | --- |
| M4 | Automatic machine gunfire, with a short echo layer | c85b31079a96e9da48de03a103ad7092d95933a9efcc4f3da2a3b556038ebdaa |
| AK | Gunshot | 76036329f1717b63554839ba55f9b7e0f0b6bfe6fb3eb523abb5579679a9dd98 |
| P9, echo layer | Gunshot echo | b8e1d34645d11d69f6211ab34fd5961f764b89e552e46b47200c302169de0ea2 |
| Reload | Gun magazine load | 2b05cc1d8a3855692c89ffa6505ce645cb5ed0935c2a1bcf2421e93f78e1cc24 |

## Versions 2.1 and 2.2

The three firing effects are adapted from The Free Firearm Sound Library by Ben Jaszczak, Brian Nelson, Kevin Heras and Matthew Nanney. The recordings are dedicated to the public domain under [CC0 1.0](https://creativecommons.org/publicdomain/zero/1.0/).

[Original collection](https://opengameart.org/content/the-free-firearm-sound-library) · [Source and CC0 manifest](https://github.com/euuuuuuan/fatal-funnel-public/blob/main/CREDITS.md) · [CC0 clips](https://github.com/euuuuuuan/fatal-funnel-public/tree/main/apps/game/public/sfx).

| Source clip | SHA-256 of downloaded MP3 |
| --- | --- |
| rifle_556.mp3 | 2eb88ec445f9f16aa1390c31c55022be09a066b7c7de733c0401b09c23fa01ad |
| rifle_762.mp3 | fe6666832d7e4ae52bdb23565181a077e7afb763e9ca06ad24c18b4a58ff91a2 |
| pistol_9mm.mp3 | 9c21d987d1d8622441a8af64b949d55f7867bf70b652a9c0f81fa6024288d304 |

Edits include trimming to individual events, tone shaping, early reflections, a short courtyard tail and peak limiting. The original versions of RangeSounds.inl store the finished mono samples for offline playback. Interface and plate sounds are generated separately.
