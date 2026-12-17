# ModBank

ModBank is a dual multimode filter effect for Reason. It is inspired by the Sherman Filterbank 2.

Not affiliated with, endorsed by, or sponsored by Sherman or Herman Gillis. Sherman and Filterbank are names of their respective owner.

It is a universal macOS plugin (VST3, Audio Unit, and a standalone app) and a Windows x64 plugin (VST3 and a standalone app): two resonant 12 dB filters, an input drive, parallel-to-serial routing, a harmonic gearbox, an envelope follower, an ADSR, an output AR, an LFO that runs up into audio rate, FM and AM, and audio or MIDI tracking. The panel is labeled **ModBank**. The name in the host is ModBank.

The program is free software under the GNU Affero General Public License v3. The full text is in [LICENSE](LICENSE). JUCE is used under that same AGPLv3 option. Notes on that, and on the synthesized demos, are in [LICENSES.md](LICENSES.md). A hardware summary is in [docs/HARDWARE_NOTES.md](docs/HARDWARE_NOTES.md). The factory presets and where the ideas came from are in [docs/PRESETS.md](docs/PRESETS.md).

![ModBank panel, Acid Squash](docs/screenshots/panel-acid.png)

![Init](docs/screenshots/panel-init.png)

![Beef Parallel](docs/screenshots/panel-beef.png)

## Downloads / Testing

macOS universal and Windows x64 builds are on the
[latest release](https://github.com/donrelyea/modbank/releases/latest).
The files are public. A GitHub account is not required to download them.

- **macOS.** Unzip `ModBank-macOS-universal.zip`. Copy `ModBank.vst3` to
  `~/Library/Audio/Plug-Ins/VST3/` and rescan. The Audio Unit and the
  standalone app are in the same zip. Reason install steps are below.
- **Windows.** Unzip `ModBank-Windows-x64.zip`. Copy `ModBank.vst3` to
  `C:\Program Files\Common Files\VST3\` and rescan the DAW.
  `INSTALL-WINDOWS.txt` in the zip says the same thing. The standalone,
  when the build includes it, is `ModBank.exe`.

A macOS zip is signed and notarized when the signing secrets are set.
An unsigned download still needs the quarantine command under
[Unsigned builds](#unsigned-builds).

## Install in Reason

1. Copy `ModBank.vst3` to `~/Library/Audio/Plug-Ins/VST3/`.
   The system folder `/Library/Audio/Plug-Ins/VST3/` also works.
   The Audio Unit, if you want it in another host, goes in
   `~/Library/Audio/Plug-Ins/Components/`.
2. In Reason, open **Reason > Preferences > Folders** and make sure
   `~/Library/Audio/Plug-Ins/VST3` (or the system VST3 folder) is listed and
   ticked. Reason scans VST3 on launch.
3. Quit and relaunch Reason. ModBank shows up as an effect under **Relyea**,
   with a VST3 badge.

### As an insert

Select the Mix Channel or the audio track. In the rack device, click an empty
slot in the **Insert FX** section and choose ModBank. It can also sit between
two rack devices as an ordinary effect: create it from the browser and wire
the output of the previous device into it.

### As a send

Open the Main Mixer. In the send-effect row, click an empty send and choose
ModBank, then turn up that send on the channels that should hit it. If the
send browser does not list the VST, create ModBank on its own Mix Channel and
use that channel as a return: route a Reason send to it, or feed it from a
Spider splitter, and leave the insert path for the channels you want fully wet.

Reason's delay compensation sees the latency the plugin reports (the
oversampler). The dry/wet knob inside ModBank is already aligned to that same
delay, so a half-wet insert does not flam against itself.

### Unsigned builds

CI uploads an unsigned plugin unless the signing secrets below are set. macOS
will quarantine that download. In Terminal:

```bash
xattr -dr com.apple.quarantine ~/Library/Audio/Plug-Ins/VST3/ModBank.vst3
```

Do the same for the `.component` and the `.app` if you copied those over too.
You only need this for an unsigned zip. A stapled Developer ID build does not.

The standalone app is `ModBank.app`. It has the same panel. It has no MIDI
keyboard of its own; play audio into it, or send it MIDI from another app if
you want the envelope and the key track.

## Automation in Reason

Every knob, switch, and button on the panel is a host parameter. The test
suite checks that the parameter list and the panel controls are the same set.

1. Put ModBank on a Mix Channel or an audio track and make sure that device
   has a sequencer track (right-click the device and create a track for it if
   the mixer channel's track is the one you want to automate).
2. In the sequencer, open the automation lane's parameter menu. ModBank's
   parameters are listed by the names on the panel: Filter 1 Frequency, Input
   Gain, Routing, LFO Rate, and the rest.
3. Draw or record. A stepped lane does not click. Continuous controls glide
   inside the block, about 10–20 ms. Switches (EQ, track, harmonics, trigger
   source, oversampling) change when the lane moves them; they are positions,
   not fades.

Shift, Ctrl, or Command while dragging a control is fine adjust. Double-click
resets that control to its default. Tooltips draw over the panel and do not
move the modules.

Reason does not always route MIDI into an effect. The audio trigger is the one
that works as an insert or a send with no notes attached: the input level
opens the ADSR and the output AR. SensiTrig lowers that threshold. If a host
does deliver MIDI, set Trigger to MIDI or Audio+MIDI. Notes start the
envelopes. Track set to MIDI puts filter 2 on the note (A4 is 440 Hz) and
filter 1 on the selected harmonic. Pitch bend moves the filter pitches by up
to an octave either way.

## Panel

Eight modules, left to right: Input, Filter 1, Filter 2, Routing, Follow,
ADSR, LFO, Output. The jacks and the two cables are decorative.

- **Input.** Gain into an asymmetric clip, a high EQ, Normal / SensiTrig /
  Limit, and a noise/feedback amount that defaults to zero.
- **Filters.** Frequency, resonance (the top of the knob self-oscillates), a
  continuous low-pass / band-pass / high-pass mix, a correction knob (left
  cancels the band, right builds a notch), and bipolar ADSR and follower
  amounts.
- **Routing.** Parallel to serial, the harmonic gearbox, track, transpose, FM.
- **Follow and ADSR.** The hardware uses one generator and a switch. ModBank
  runs both at once. Trigger picks audio, MIDI, or either.
- **LFO.** Rate from a slow sweep into audio rate, bipolar depth (left of
  center flips filter 1), shape, and optional tempo sync.
- **Output.** Dry/wet, level, AM from filter 2, the output attack/release,
  the safety limiter, oversampling (2x, 4x, 8x), and Stereo or Split
  (filter 1 on the left, the main mix on the right).

The preset row is previous / category / name / next, then A, B, and Copy.
A and B are two stored snapshots of the whole panel. Copy writes the one you
are hearing onto the other. They are stored in the plugin state. They are not
automation lanes: recalling a slot replaces the parameter set.

Factory programs are listed in [docs/PRESETS.md](docs/PRESETS.md).

## Build

JUCE 9.0.6 is fetched by CMake and used under the GNU AGPLv3, the same license as this repository. See [LICENSE](LICENSE) and [LICENSES.md](LICENSES.md).

Linux (tests, the renderer, VST3, and the standalone):

```bash
sudo apt-get install -y cmake ninja-build g++ pkg-config \
  libfreetype6-dev libx11-dev libxrandr-dev libxinerama-dev libxcursor-dev \
  libxext-dev libxcomposite-dev libgtk-3-dev libasound2-dev
cmake -S . -B build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_CXX_COMPILER=g++
cmake --build build --parallel
ctest --test-dir build --output-on-failure
./build/ModBankRender --demos demos
```

Pass `-DMODBANK_JUCE_PATH=/path/to/JUCE` to skip the download. Pass
`-DMODBANK_BUILD_PLUGIN=OFF` to build only the engine tests.

macOS universal (arm64 + x86_64), deployment target 11.0:

```bash
cmake -S . -B build -G Ninja \
  -DCMAKE_BUILD_TYPE=Release \
  -DCMAKE_OSX_ARCHITECTURES="arm64;x86_64" \
  -DCMAKE_OSX_DEPLOYMENT_TARGET=11.0
cmake --build build --parallel
```

macOS products land under `build/ModBank_artefacts/Release/`:

- `VST3/ModBank.vst3`
- `AU/ModBank.component`
- `Standalone/ModBank.app`

Windows x64 (Visual Studio, Release):

```bat
cmake -S . -B build -A x64
cmake --build build --config Release --parallel
ctest --test-dir build -C Release --output-on-failure
```

`ModBank.vst3` and `ModBank.exe` land under `build/ModBank_artefacts/Release/`.

## Tests

`ModBankTests` does not link JUCE. It checks that the parameter table and the
panel controls are the same set (same ids, no duplicates, defaults inside
range, a tooltip on every control), that there are at least 32 presets with
at least six each for drums, synths, vocals, and guitars, and that every
preset stays inside the parameter ranges.

On the audio path it checks silence in for silence out on Init, low-pass and
high-pass slope, the notch from the correction knob, a steeper serial path
than parallel, drive that compresses instead of scaling, smoothing across a
cutoff jump, the limiter holding the peak under full scale, oversampler gain
and a dry-path delay that matches the reported latency, self-oscillation near
the cutoff, the octave harmonic, MIDI-triggered oscillation on the note, a
note that starts mid-block staying silent before that sample, a fuzz of
random parameters that stays finite, and every factory preset staying finite
with the limiter on.

## CI

`.github/workflows/macos.yml` runs on every push and pull request. It builds
the universal VST3, AU, and standalone app, runs the unit tests, renders the
audition demos, runs [pluginval](https://github.com/Tracktion/pluginval) 1.0.4
at strictness 5 (GUI fuzzing skipped), and uploads `ModBank-macOS-universal.zip`.
That zip contains the plugin bundles, `demos/`, and this README.

`.github/workflows/windows.yml` runs on every push, pull request, and manual
dispatch. It builds Release x64 with CMake and MSVC, runs the unit tests,
runs pluginval 1.0.4 at strictness 5 (GUI fuzzing skipped, validated in
process), and uploads `ModBank-Windows-x64.zip`.

`.github/workflows/release.yml` runs when a `v*` tag is pushed, and on demand
when you pass a tag. It builds both zips. The macOS zip uses the same
sign-and-notarize step and the same secrets as `macos.yml`. Both zips are
published on a public GitHub Release for that tag.

A workflow run's **Artifacts** section has the zip from that run. Published
builds are on the [latest release](https://github.com/donrelyea/modbank/releases/latest).

JUCE sources are cached between runs. On macOS the compile uses ccache when
it is installed. That job is capped at 45 minutes and builds with three
parallel jobs so a private-repo macOS minute budget is not spent on a huge
fan-out. The Windows job is capped at 60 minutes.

### Signing secrets

The sign-and-notarize step runs only when all of these repository secrets
exist. If any are missing, the artifact is unsigned and still usable after
the `xattr` command above. `release.yml` runs that same step.

| Secret | What it is |
| --- | --- |
| `MACOS_CERT_P12_BASE64` | Base64 of a Developer ID Application `.p12` |
| `MACOS_CERT_PASSWORD` | Password for that `.p12` |
| `APPLE_API_KEY_P8_BASE64` | Base64 of the App Store Connect API `.p8` key |
| `APPLE_API_KEY_ID` | The key's Key ID |
| `APPLE_API_ISSUER_ID` | The issuer ID shown above the keys |
| `APPLE_TEAM_ID` | The 10-character Team ID |

Add them under **GitHub repo > Settings > Secrets and variables > Actions**.

Export the certificate from Keychain Access:

1. Open **Keychain Access**, select the **login** keychain (or wherever the cert lives), and choose **My Certificates**.
2. Find **Developer ID Application: Your Name (TEAMID)**. Expand it so the private key is included.
3. Select the certificate **and** its private key, then **File > Export Items…**.
4. Format: **Personal Information Exchange (.p12)**. Set a password. That password is `MACOS_CERT_PASSWORD`.
5. Base64 it without a line wrap and put the result in `MACOS_CERT_P12_BASE64`:

```bash
base64 -i Certificates.p12 | pbcopy
```

Create the notary key:

1. Go to [App Store Connect > Users and Access > Integrations > App Store Connect API](https://appstoreconnect.apple.com/access/integrations/api).
2. Generate a key with access that can notarize (Admin or App Manager). Download `AuthKey_XXXXXXXXXX.p8`. You can download it once.
3. The **Key ID** is `APPLE_API_KEY_ID`. The **Issuer ID** at the top of the page is `APPLE_API_ISSUER_ID`.
4. Base64 the `.p8`:

```bash
base64 -i AuthKey_XXXXXXXXXX.p8 | pbcopy
```

That clipboard value is `APPLE_API_KEY_P8_BASE64`.

The Team ID is on [developer.apple.com/account](https://developer.apple.com/account) under Membership, and it is also the ten characters in the certificate name. That is `APPLE_TEAM_ID`.

The workflow imports the `.p12` into a temporary keychain, signs the VST3, AU, and app with the Developer ID Application identity and a secure timestamp, submits each bundle to `notarytool` with the API key, then staples the ticket.
