# Factory presets

Thirty-six programs ship with the plugin. The knob values were written for ModBank. They are not a transcription of a Sherman patch sheet. The Filterbank 2 manual includes a memory notation sheet and named setting sketches; that booklet is Sherman's copyrighted manual, so those sheets were not copied. Public posts describe *how* people use the box (a fifth below on a vocal, a short gate on a drum loop, a little drive and an open filter for color). The presets below are original settings aimed at those jobs, and the notes say which description suggested the idea.

Categories in the panel menu: Init, Drums, Synths, Vocals, Guitars, FX/Creative.

## Init

| Preset | Idea |
| --- | --- |
| Init | Filters mostly open of resonance, follower and LFO at rest, full wet, limiter on, 2x oversampling. Silence in, silence out. |

## Drums

| Preset | Idea | Where the idea came from |
| --- | --- | --- |
| Kick Thump | Serial lows, a little resonance, the follower opens filter 1 on the hit, short output release | Gearspace, "Sherman Filterbank 2 - experience using Line in". schmuck's starting point: set the input dirt first, then pull the cutoff back and bring resonance up. Envelope follower for rhythmic material. |
| Snare Notch | Band-pass with the correction knob full right, so the band cancels and a notch is left, blended with a second low-pass | Filterbank 2 manual, lesson 1: a notch for an ugly snare harmonic or hum. The manual states the algebra; this preset is one setting that uses it. |
| Hat Grain | Both filters high-pass, hi-boost, short follower | Same "start from the material" approach, aimed at hats and room rather than the body of a kick. |
| Loop Dirt | Hot input in Limit so the filters can still resonate, serial, some FM and a slow LFO | Manual lesson 1: too much input pushes the resonance peaks away; Limit is the switch that gives the filters room. ModWiggler threads on drum mangling. |
| Drum Gate | Band-pass pair, attack and release of the output AR almost closed | Manual lesson 5: minimum attack and release on a drum loop is a rhythmic gate. |
| Beef Parallel | Parallel lows left fairly open, drive up, a little AM, not fully wet | ModWiggler, "Using a sherman with your modular" (nkhalilian): the unit used mainly to beef up drums. A later reply in "Who is using a sherman filterbank with Euro?" on using it lightly for color as well as for mangling. |
| Tom Body | Low band-pass pair, follower pulls the cutoff down after the hit | Follower-as-rhythm, from the manual's envelope-follower lesson, on a tom rather than a loop. |

## Synths

| Preset | Idea | Where the idea came from |
| --- | --- | --- |
| Serial Ladder | Harmonic 1, both low-pass, serial, so two matched 12 dB stages. Filter 2 frequency is fully left (classic sync, no range extension). Positive ADSR on filter 1. | Manual lesson 3: two 12 dB filters in series, tuned together, are a 24 dB filter. |
| Acid Squash | Same ladder, resonance high enough to speak, short decay, sustain at zero, a little FM | Manual lesson 4's aside about getting TB-303 sequencer behavior by triggering the box from a sequence. This is the filter half of that idea: a squelch, not a 303 emulator. |
| Formant Pair | Two band-passes an interval apart, slow opposite LFO | Parallel band-passes as a rough vowel, from the general "two peaks" use people describe. Not a copy of a named patch. |
| FM Bark | Strong FM, band-pass into a low-pass, short ADSR | Manual lesson 7: FM amount on a monophonic source, resonance matters, back the knob off from maximum once it barks. |
| Pad Swirl | Open lows, opposite LFO, partly dry | Manual lesson 4: LFO depth to the left moves filter 1 opposite filter 2. A slow setting of that. |
| Octave Bass | Harmonic 2 (one octave down), serial lows, follower | Manual harmonics table: position 2 is `f1 / 2`. |
| Fifth Lead | Harmonic 1.5, both band-pass, mostly parallel, ADSR on filter 1 | Manual harmonics table: 1.5 is a fifth down. Heard on a lead rather than a vocal. |

## Vocals

| Preset | Idea | Where the idea came from |
| --- | --- | --- |
| Fifth Harmony | Slight drive, harmonic 1.5, both band-pass, resonance kept low, mostly parallel, not fully wet | sherman.be reviews page: input distorting only slightly, filter 2 a fifth below filter 1, band-pass, "a little resonance goes a long way", used on stacked vocal harmonies. |
| Telephone | High-pass into a low-pass, serial | A narrow band, the sort of specialized EQ the manual lists as a studio use. |
| Soft Air | Hi-boost, gentle high-pass, mostly dry | ModWiggler comments on using the box lightly for color rather than always mangling. |
| Radio Push | Band-pass, more drive, some AM, hi-cut | The overdrive-plus-band character called out across the Tape Op review and the manual's input lesson. |
| Whisper Gate | SensiTrig, output AR with a little attack, high-pass into a band-pass | Manual: SensiTrig makes triggering twice as sensitive, the example given is a clean string pad. Used here on a quiet vocal-like source. |
| Slow Vowel | Two band-passes, mild LFO | A slower version of the formant idea, for a sung line. |

## Guitars

| Preset | Idea | Where the idea came from |
| --- | --- | --- |
| Box Overdrive | Strong input, Limit on, serial lows with little resonance | Manual applications list: "Guitar overdrive effect box". Limit keeps the resonance from being choked, which the manual describes. |
| Tracking Lead | Audio track, +Quint, FM opened a little, band-pass, harmonic 1 so the two filters sit together on the tracked pitch | Manual lesson 9: open the FM knob a bit to wake tracking and +Quint; +Quint is for monophonic lines and is described as dirty. The manual also says tracking is not quick enough for a fast guitar solo. |
| Follower Wah | Low-pass with a strong positive follower and some resonance, a second low-pass in series | Manual lesson 6: envelope follower on a dynamic source (the lesson names bass guitar among others), sensitivity together with the filter amount. |
| Cocked Mid | Band-pass parked in the midrange, resonance up on filter 1 | A fixed wah-like band. Common filter use; not from a specific sheet. |
| Octave Fuzz | Heavy drive, Limit, harmonic 2, serial | Harmonic 2 from the manual's table, with the overdrive the manual lists for guitar. |
| Light Color | A few dB of drive, hi-boost, open lows, mostly dry | ModWiggler, "Who is using a sherman filterbank with Euro?": lightly for some color. |

## FX / Creative

| Preset | Idea | Where the idea came from |
| --- | --- | --- |
| Self Osc Drone | Both band-passes near self-oscillation, long output release, slow LFO, trigger from audio or MIDI | Manual and Tape Op: resonance self-oscillates very easily. Long AR release lets the oscillation ring after the input drops. |
| Phase Sweep | Parallel lows at different cutoffs, opposite LFO | Manual lesson 3: in parallel, offsetting the two cutoffs makes a dip; modulating it is described as phasing-like. The manual's "PHASING 1" drawing was not copied. |
| Ring Crush | AM high, filter 2 band-pass and resonant | Manual lesson 8: with nothing in the AM jack, filter 2 is the modulator, so its resonance matters more than filter 1's. AM can override the output AR. |
| Transient Chop | Short output AR on a band-pass | The drum-gate trick from lesson 5, filed with the creative presets because it works on any transient. |
| Notch Drift | Both correction knobs toward the notch, LFO on the cutoffs | Lesson 1 notch, plus the "changing the frequency provides a kind of phasing" remark. |
| Chaos FM | FM almost full, high resonance, serial | Lesson 7 again, pushed past the "back it off" point on purpose. |
| Feedback Noise | The noise/feedback knob up, band-pass, serial | Manual addendum: from serial number 7786 the input can become a noise and feedback generator when no jack is plugged. ModBank's knob is a simplified version and defaults to zero. |
| Audio Rate | LFO up in the audio range on a band-pass | Manual lesson 4: past the center click the hardware LFO becomes an audio-rate oscillator. ModBank uses one logarithmic rate knob for both ranges. |
| Split Filters | Output mode Split, low-pass on the left, high-pass on the right | Manual lesson 3: Out 1 and Main Out can be panned apart. Split is the plugin's stereo version of that. |

## Demo files

`demos/` has before/after MP3s rendered by `Source/RenderMain.cpp`:

| File | Source | Preset |
| --- | --- | --- |
| `drums-before.mp3`, `drums-after.mp3` | Synthesized kick, snare, and hat | Beef Parallel |
| `synth-before.mp3`, `synth-after.mp3` | Two detuned saws, a short bass line | Acid Squash |
| `vocal-before.mp3`, `vocal-after.mp3` | Pulse with vibrato through three resonators. Vocal-like, not a recording | Fifth Harmony |
| `guitar-before.mp3`, `guitar-after.mp3` | Karplus-Strong pluck | Follower Wah |

Each pair is peak-normalized together. See [LICENSES.md](../LICENSES.md).
