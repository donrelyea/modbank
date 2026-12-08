# Sherman Filterbank 2 — notes for ModBank

ModBank is a dual multimode filter effect inspired by the Sherman Filterbank 2, designed by Herman Gillis. It is not a Sherman product, and these notes are not a manual. They record what the published descriptions say the hardware does, and where the plugin follows that, simplifies it, or leaves it out.

Nothing here is a copy of the Filterbank manual's lessons, drawings, or memory sheet. Short facts are paraphrased and the source is named.

## What it is

The Filterbank 2 is a desktop (also rack and Compact) analog effect: one mono input, two 12 dB/octave state-variable filters, a drive stage Sherman describes as tube-like overdrive, and a small modulation section. It is meant to sit on a synth, a drum machine, a guitar, a microphone, or a mixer send. The designer is explicit that it is not a clean digital filter: the version 2 preface says a 24-bit DSP filter and a plug-in have nothing in common with the box, that filter 2 has more resonance than filter 1, and that filter 2 makes more clock noise at low cutoff. The low end can go below 1 Hz. The manual warns that those frequencies can damage speakers.

Sources: Filterbank 2 English manual (the "Abuser's Manual"), preface and lesson 1, PDF at <https://www.rawvoltage.wien/pdf-attachments/manual2en.pdf>. Sherman's product page, <http://www.sherman.be/index.php/products/filterbank>.

## Versions

These are the distinctions that showed up in Sherman's own pages and in reviews. "Filterbank 2+" and "Filterbank 2.5" did not turn up as separate product names.

- **Filterbank (version 1)** is discontinued. Sherman's product page lists what version 2 added: five switches, a pedal jack, two LEDs, a reworked panel, and changes inside for what they call better sound quality.
- **Filterbank 2** is the desktop unit the manual describes. The same circuit, with small layout differences, also shipped as the **Compact** (Sound On Sound, Rory Dow, August 2019), the **Rack** (adds an LFO output jack; half-plugged it is a square), and the **Dual Rack** (two units, MIDI channels 1 and 2 instead of 16).
- **Serial 7786 and higher** add a noise / feedback generator on the input. Sherman's manual addendum (updated 15 November 2017) describes four behaviors depending on which output jacks are plugged, including a sample-and-hold of the feedback clocked from filter 1.
- **Serial 8280 and higher** add what the addendum calls the harmonic **range extension**. Before that, in harmonic sync the filter 2 frequency knob and its ADSR amount did nothing. After that, if those knobs are off zero, both center frequencies move, the harmonic ratio shrinks toward unison, low-pass and band-pass lose low end, high-pass gains low end, and the filters cross-modulate. The addendum lists the knob, the ADSR, the LFO, FM, and the mod wheel as things that drive it.
- The addendum also describes a middle position on some ADSR switches that was a manufacturing accident: the LFO can freeze or softly retrigger the ADSR. That was left out of ModBank on purpose.

Sources: Sherman product page (v1 vs v2 list); FB2 manual addendum, <http://sherman.be/index.php/support/downloads/item/fb2-manual-addendum>; Sound On Sound Compact review, <https://www.soundonsound.com/reviews/sherman-filterbank-2-compact>; Gearspace thread on desktop vs compact vs rack.

## Signal flow

One mono input. Roughly:

1. Input gain, with a three-way high EQ (flat / hi boost / hi cut) and a three-way mode (normal / SensiTrig / Limit).
2. The input splits according to the parallel/serial balance.
3. Filter 1, then filter 2. In parallel both hear the input and the outputs sum into the main VCA. In serial, filter 1 feeds filter 2 and the main VCA hears filter 2. The knob is continuous, not a switch. Out 1 always carries filter 1. Plugging Out 1 removes filter 1 from the main mix, so the two filters can be panned apart.
4. Both output VCAs are driven by an attack/release envelope (the AR) and can be amplitude-modulated.
5. A bypass/effect knob mixes the incoming signal with the processed signal.

Modulation that moves the cutoffs: a bipolar ADSR amount per filter, an LFO with a bipolar depth that reverses filter 1 when turned left, and an FM amount that moves both filters from an audio source. A harmonics switch can slave one filter to the other. A tracking switch can slave filter 2 to the pitch of the input.

## The filters

Each filter is a 12 dB/octave multimode circuit with resonance that self-oscillates easily. Tape Op (review of the Filterbank 2) says a little resonance is already a lot, and that the filters will self-oscillate very readily. The manual's own reviewers' page says the same thing in the vocal example: "a little resonance goes a long way."

Two controls shape the response, and the manual gives the mix as arithmetic rather than as a mode switch:

- **Low / band / high** is one knob. Center is band-pass. The manual's beginner path is to leave the correction knob in the middle and sweep this one.
- **Correction** (the manual calls it an anti-mix) goes from "minus band-pass" on the left, through zero, to "minus band-pass plus low-pass and high-pass" on the right.
  - Band-pass plus a full left turn is band minus band, which the manual says goes almost to silence.
  - Band-pass plus a full right turn, resonance down, leaves low + high: a notch. Sweeping it is described as a sort of phasing, useful on a snare ring or on hum.
  - Halfway to the right from band-pass is given as `band + 0.5 (−band + low + high) = 0.5 (band + low + high)`.

Filter 2 can run free, or it can be locked to filter 1 through an 11-position "gearbox" plus a Free position. The manual's table, paraphrased:

| Position | Filter 2 cutoff | The manual's description |
| --- | --- | --- |
| Free | its own knob | independent |
| 1 | freq 1 | equal |
| 1.5 | freq 1 / 1.5 | a fifth down |
| 2 | freq 1 / 2 | an octave down |
| 3 | freq 1 / 3 | two fifths down |
| 4 | freq 1 / 4 | two octaves down |
| 5 | freq 1 / 5 | a minor third, two octaves down |
| 6 | freq 1 / 6 | three fifths down |
| 7 | freq 1 / 7 | two semitones above three octaves down |
| 8 | freq 1 / 8 | three octaves down |
| 9 | freq 1 / 9 | two semitones under three octaves down |
| 16 | freq 1 / 16 | four octaves down |

In that classic sync, filter 2's frequency knob and its ADSR amount do nothing. A blue LED marks sync. The later range-extension behavior (serial 8280+) gives those knobs a different job, described above. The manual also says that in sync, filter 1's frequency is the nth harmonic of filter 2, which is the same ratio written the other way.

Two filters at the same cutoff in series are described as a 24 dB filter. Some series combinations pass almost nothing (high-pass into a lower low-pass, while sync forces filter 2 to be at or below filter 1).

## Input, drive, trigger

The input knob is the overdrive. The manual says turning it up adds harmonics, and that too much level pushes the resonance peaks aside so the resonance knobs seem dead. The useful zone is described as the line between a distorted racket and a noisy, low-dynamic sound. Hi-boost is "effective at low input level"; hi-cut is "effective at high input level."

SensiTrig makes audio triggering twice as sensitive (the example is a clean string pad). Limit "leaves the filters more breathing room" for self-oscillation when the input is slammed.

Audio triggering compares the input (or a signal in the trigger jack) to a threshold. Lights show when the AR and the ADSR are being triggered. With no jack in the trigger input, the audio input is the trigger.

## Modulation

**AR (output).** Attack and release on the Out 1 and main VCAs. Minimum attack and release on a drum loop is a rhythmic gate; the manual notes that the attack is not instantaneous and that a little punch is lost. MIDI controller 5 speeds the attack (0 is fastest, 63 is the power-up default). ModBank puts that whole range on the attack knob instead of hiding it on a controller.

**ADSR.** Attack, decay, sustain, release, with a bipolar amount per filter (center is off). It can be triggered by the input, by a second source in the trigger jack, by a gate, or by MIDI. At power-up the attack, decay, and release speeds are initialized to a quarter of their maximum (controller value 63 on an exponential scale); sending 0 makes them up to four times faster. A toggle turns the same generator into an **envelope follower**: attack and release stay, the sustain knob becomes sensitivity, decay does nothing. The follower's trigger jack becomes an input, so a different signal can drive it. In follower mode, attack and release are not MIDI-controllable on the hardware.

**LFO.** Triangle by default. A three-way switch selects a saw, or a triangle that restarts from the AR trigger (the manual's "pumping grooves"). The speed knob has a center click: left of it is a low-frequency range, right of it runs into audio rate. Depth is one knob for both filters. To the right they move together. To the left, filter 1 moves the other way. Two-color LEDs show the phase of a slow cycle. MIDI can restart the LFO; the manual's method is the same C4 / C#4 pair used to block and unblock audio triggering of the ADSR, and it describes that retrigger as a bit random.

**FM.** One amount, both filters. With no jack in the FM input, the modulation is internal (the lesson demonstrates it with the sound you are already processing). A jack replaces that with an external audio, LFO, or CV source, including a DC voltage. The manual suggests patching the ADSR output into FM if you want one MIDI-controllable amount for both filters, and patching the main output into FM, listening only to Out 1, for a subharmonic feedback FM.

**AM.** One amount, both output VCAs. The manual says this is where the box gets "warm, fat and extremely aggressive," and that because it is a multiply it can get loud and can override the AR. With no jack, the modulator is filter 2's output, so filter 2's resonance matters more than filter 1's. A jack replaces that. Patching the ADSR into AM makes the ADSR a second dynamics stage; in follower mode that is described as an expander.

**Tracking and transpose.** A three-way tracking switch: off, track, track low. Tracking tunes filter 2 to the pitch of a monophonic input and makes filter 1 follow through the harmonics switch. Example from the manual: harmonics on 2 means filter 1 is an octave above filter 2 while both follow the note. Track Low is the same idea aimed at bass. A white LED lights when the tracker locks. The manual says it is not fast enough for a "supersonic" guitar solo, and that on a complex signal it hunts the strongest harmonic, which can be useful with the resonance down ("smells like grunge").

A second three-way switch is transpose: off, +octave, +quint. +Quint is only for clean monophonic signals, needs the FM knob opened a bit, and is described as a dirty octaving submodulation rather than a clean interval. The manual's advice for learning tracking is to start with filter 1's frequency at minimum and only then "overmodulate."

**Pedal.** A jack can sweep filter 1 or toggle bypass, using a rewired wah pedal. Rack units add the LFO output mentioned above.

## MIDI on the hardware

The manual says 12 parameters are MIDI-controllable. From the lessons and the addendum, the map that is actually described includes:

- Controller 5 scales ADSR and AR speeds (and the manual's "unknown control 5" shows up again as a modulator of the patched "weird LFO" trick).
- Notes can trigger the ADSR and the AR, and can block or unblock audio triggering. C4 then C#4 is the documented unblock/block pair, and that edge also restarts the LFO.
- Pitch wheel and mod wheel routing depends on Free vs harmonic vs range-extension, and on the transpose switch. The addendum's table is the source for that. In short: the pitch wheel generally moves filter 1 (and filter 2 as well when they are synced); the mod wheel moves filter 2 when the filters are free, and moves the range extension when that circuit is active.
- Program and volume messages exist; the manual's troubleshooting says a MIDI volume message can mute the outputs.
- Other models use MIDI channel 16. The Dual Rack uses channels 1 and 2.

ModBank does not emulate that controller map. Every panel control is a host parameter instead. Notes, pitch bend (±12 semitones), and the mod wheel are the MIDI the plugin still listens to. See the gaps below.

## How people say it sounds

The character that comes up over and over is not "transparent EQ." It is drive, resonance that arrives early, and modulation that is happiest when it is a bit too far.

- **Drums.** ModWiggler users talk about beefing drums up and about the box being hard to tame. A Gearspace reply (schmuck, in the line-in thread) is the practical starting recipe: cutoff open, resonance and modulation at zero, set the input dirt against the source level, then close the cutoff and raise resonance, using the input knob again because resonance and distortion interact. Follower for rhythmic parts, LFO otherwise. Treat the two filters as having different jobs.
- **Vocals.** The review hosted on sherman.be describes a slight input distortion, filter 2 a fifth below filter 1, band-pass, very little resonance, on stacked harmonies. The result is described as odd and pretty, not as a telephone effect.
- **Guitar.** The manual lists it as a guitar overdrive. Tracking plus +Quint, with FM opened slightly, is the manual's monophonic lead suggestion, with the caveat about speed.
- **Color vs. destruction.** Several ModWiggler posts say the best results are often the subtle ones, with CV or MIDI doing the movement after the panel is set, and that the same box is also used to mangle.

Tape Op's review matches the control layout above and adds that harmonic mode can jump in level, misbehave at the bottom of the frequency knobs, and produce output below 1 Hz if you are careless.

## What ModBank keeps

- Two 12 dB multimode filters, low-pass through band-pass through high-pass on one continuous knob.
- The correction mix, using the manual's algebra: left subtracts band-pass, right subtracts band-pass and adds low-pass plus high-pass.
- Resonance that reaches stable self-oscillation. Filter 2 is biased slightly hotter than filter 1, which is the relationship the version 2 preface states, not a measured offset from a unit.
- Parallel through serial on one knob, with the serial path feeding filter 1 into filter 2.
- The harmonic ratios in the table above. Fully left on filter 2's frequency, with its amounts at zero, is the classic "those knobs do nothing" sync. Away from that, both cutoffs transpose, the ratio collapses toward unison, low-pass/band-pass thin out, high-pass fills in, and a little cross-modulation appears. That is a reduced version of the serial 8280+ range extension, not a trace of the circuit.
- Input gain into an asymmetric soft clip, hi boost / hi cut, SensiTrig (threshold halved), and Limit (the clipper into the filters is held down so resonance can still speak).
- An ADSR and a separate envelope follower, each with its own bipolar amount per filter. The hardware picks one or the other with a switch. The plugin runs both, because the panel is drawn as two modules.
- An output AR, shared trigger source (audio, MIDI, or both). SensiTrig only changes the audio threshold.
- LFO: triangle, saw, or triangle restarted by the AR gate. Depth to the right moves both filters together; depth to the left flips filter 1. Rate runs from about 0.05 Hz to about 800 Hz on one log knob, which replaces the hardware's center click. Tempo sync uses the host clock and a division control.
- FM of both cutoffs from the driven input. +Quint adds a rectified grit on top of a 3/2 pitch shift, and that grit follows the FM knob, which is the manual's "open the FM knob a bit."
- AM of both outputs from filter 2, able to outweigh the AR as the amount goes up.
- Audio pitch track and a slower low range, plus MIDI note tracking. In track, filter 2 follows the pitch and filter 1 follows the harmonic ratio. Transpose is off, +octave, or +quint on that tracked pitch.
- Dry/wet (the bypass/effect balance), output level, and a split mode that puts filter 1 on the left and the main mix on the right.
- A noise/feedback amount, defaulting to zero, standing in for the serial 7786+ generator: noise plus a sample-and-hold of the filter output clocked near filter 1's cutoff. It also opens the output gate, since on the hardware that noise *is* the input when nothing is plugged in.

The filters are nonlinear zero-delay-feedback state-variable filters with the integrators softly limited once resonance is high, so a full-resonance setting oscillates and then sits at a bounded level. Drive and filters run at 2x, 4x, or 8x. The oversampler is a cascaded linear-phase half-band, and its delay is what the plugin reports to the host. The dry path inside the mix is delayed by the same amount. Parameter moves are smoothed (about 10–20 ms) so a stepped automation lane does not click. Denormals are flushed. A switchable output soft clip is on by default; with it off, samples are still hard-clamped so a host cannot be handed a NaN.

## What was left out, and what is only approximate

- This is not a model of the Sherman circuit. The resonance shape, the drive spectrum, and the way the two filters misbehave together will not match a given unit. The designer's point in the version 2 preface still stands: a plug-in is a different instrument.
- No clock bleed, no temperature drift, no trimmer for the bottom frequency. Cutoff stops at 18 Hz. The hardware's sub-1 Hz range is a known speaker hazard and is not available here.
- No separate jacks. One trigger source feeds both the ADSR and the AR. FM is always the driven input, never a second audio stream. AM is always filter 2. There is no pedal, no link output, and no LFO output.
- The original MIDI controller map, the C4/C#4 audio-trigger lock, and the accidental middle ADSR switch are not implemented. Pitch bend is a fixed ±12 semitones on the filter pitches. The mod wheel adds to range extension while a harmonic is selected.
- The noise generator is one knob, not the four jack-dependent modes in the addendum.
- Range extension and +Quint are musical stand-ins for circuits the addendum and the lesson describe, not copies of them.
- The pitch tracker is an autocorrelation with a confidence gate. It will lose fast lines and dense chords. The manual already says the hardware tracker is not quick enough for a fast solo and that it hunts on complex audio.
- Self-oscillation is stabler and smoother than a hardware unit, and it does not drift with the room.
- Stereo input is processed dual-mono with shared modulation. The hardware is mono. Split mode sums to mono and pans the two taps.

## Sources

- Sherman, *Filterbank 2* English manual, PDF: <https://www.rawvoltage.wien/pdf-attachments/manual2en.pdf>
- Sherman product page, including the version 1 / version 2 list: <http://www.sherman.be/index.php/products/filterbank>
- Sherman features page: <http://sherman.be/index.php/products/filterbank/features>
- Sherman reviews page (the vocal fifth-below description is in one of the hosted reviews): <http://www.sherman.be/index.php/products/filterbank/reviews>
- Sherman, *FB2 manual addendum*, 15 November 2017: <http://sherman.be/index.php/support/downloads/item/fb2-manual-addendum>
- Tape Op, Filterbank 2 review: <https://tapeop.com/reviews/gear/169/filterbank-2-dual-analog-filter>
- Sound On Sound, Filterbank 2 Compact, Rory Dow, August 2019: <https://www.soundonsound.com/reviews/sherman-filterbank-2-compact>
- Sound On Sound, original Filterbank review: <https://www.soundonsound.com/reviews/sherman-filterbank>
- Effects Database, control list used as a cross-check: <https://www.effectsdatabase.com/model/sherman/filterbank2>
- Gearspace, "Sherman Filterbank 2 - experience using Line in for filtering & beyond": <https://gearspace.com/threads/sherman-filterbank-2-experience-using-line-in-for-filtering-beyond.813475/>
- ModWiggler, "Using a sherman with your modular": <https://modwiggler.com/forum/viewtopic.php?t=41780>
- ModWiggler, "Who is using a sherman filterbank with Euro?": <https://modwiggler.com/forum/viewtopic.php?t=113733>
- sequencer.de panel overview (German), used as a cross-check of the control names: <https://www.sequencer.de/syns/sherman/Filterbank2.html>
