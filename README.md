# UltimateFX by Umberfield Audio

UltimateFX is one effects plugin with 13 machines: digital reverbs and a plate, delays with sweep and hold, a multi-voice
pitch shifter, a four-button spatial chorus and a sonic enhancer. Each machine has its own programs and shows only the
controls it has. A green display names the machine, the program and the last control you moved.

The same engine (`Source/dsp/UltimateEngine.h`) and face (`Source/UltimateFace.h`) also run inside the Modular DAW
editions (an insert or rack unit) and inside The Workshop, so a setting sounds the same in all three.

The names are Umberfield Audio originals. The machines are modelled on the behaviour of classic studio units, and no
manufacturer's names, logos or faceplates are used.

## The machines

| # | Machine | Kind | Programs | In the spirit of |
|---|---------|------|----------|------------------|
| 1 | Ambit Echo 1580 | Digital delay and pitch | Delay, Pitch delay, ADT, Loop | An early-80s British studio digital delay |
| 2 | Ambit Room 16 | Digital reverb | Ambience, Room, Nonlin, Reverse | An early-80s British digital reverb, the nonlinear one |
| 3 | Goldleaf Plate | Plate reverb | Bright, Dark | A 70s German gold-foil plate |
| 4 | Starfield 250 | Digital reverb | Hall, Chorus hall, Space | The first famous studio digital reverb of the mid-70s |
| 5 | Polyshift H3 | Pitch shifter | Dual shift, Micro shift, Shift + delay, Crystal | A late-80s American multi-voice harmonizer |
| 6 | Lumen 20 | Digital reverb | Hall, Plate, Chamber, Room | An early-80s American studio reverb, the compact one |
| 7 | Lumen 48 | Digital reverb | Large hall, Random hall, Plate, Ambience | The 80s American flagship hall reverb |
| 8 | Lumen 70 | Digital reverb and effects | Concert hall, Rich plate, Inverse room, Bright room | A late-80s American rack reverb |
| 9 | Lumen 81 | Digital reverb and pitch | Hall, Plate, Chamber, Pitch hall | A 90s American rack reverb with pitch |
| 10 | Lumen 42 | Digital delay | Delay, Flange, Doubling, Hold | An early-80s American studio delay with a sweep |
| 11 | Spectra 90 | Multi-effect | Hall, Early refl., Gate, Reverse gate, Symphonic, Pitch | A mid-80s Japanese rack multi-effect |
| 12 | Quad Space | Stereo chorus | 1, 2, 3, 4 | An early-80s Japanese four-button spatial chorus |
| 13 | Clarity 882 | Sonic enhancer | Process | A 90s American rack sonic maximizer |

## How it works

- **Reverbs**: pre-delay, input high and low cut, four diffusers, eight early reflections, and an eight-line modulated
  feedback delay network with damping in the loop. DECAY is the RT60. The nonlinear programs (Nonlin, Gate, Reverse,
  Inverse room) gate the tail or make it rise and cut on each hit, and there DECAY sets the gate time. The pitch hall
  feeds an octave up back into the tank. FREEZE holds the tail.
- **Delays**: two lines (TIME L and R) with filtered feedback and modulation. Pitch delay shifts each repeat, ADT and
  Doubling make a short modulated double, Flange sweeps a short line, and Loop / Hold keeps the loop going with HOLD.
- **Pitch**: two voices, A on the left and B on the right, with fine detune. Micro shift is the classic one up, one
  down detune. Shift + delay and Crystal feed the voices back through a delay.
- **Chorus**: two bucket-brigade style lines swept by a triangle in opposite directions, with four depths, keeping the
  dry signal in the middle.
- **Enhancer**: three bands, with the lows held back 2.5 ms behind the highs. LO CONTOUR lifts the bottom and PROCESS
  the top, up to 12 dB each.
- **CHARACTER** gives the vintage machines their converters' colour: a narrower bandwidth (down to about 8 kHz) and fewer
  bits (down to 10) on the wet signal.

## Build

You need CMake 3.22 or later and a C++20 compiler (Visual Studio 2022 on Windows, Xcode on a Mac). JUCE 8.0.12 is
downloaded during configure.

```
cmake -B build -DCMAKE_BUILD_TYPE=Release
cmake --build build --config Release --parallel 4
ctest --test-dir build -C Release --output-on-failure
```

The engine tests check every machine and program (finite, makes sound, mix 0 is dry), the hall's decay, pre-delay, the
gate and reverse envelopes, freeze, the delay times and feedback, hold, pitch intervals, micro shift, the chorus width
and level, the enhancer's bands, and the vintage bandwidth.

## Installing (Windows, Mac and Linux)

Every push builds all three on GitHub. Open the run under **Actions** and download from its artifacts:

- **UltimateFX-Windows** (from *Build*): run `UltimateFX-Setup.exe`. The VST3 goes to `C:\Program Files\Common Files\VST3\Umberfield Audio`.
  A copy from before the Umberfield Audio folder is removed. The bare VST3 is in the download too.
- **UltimateFX-Mac** (from *Build Mac*): open `UltimateFX-Mac.pkg`, for Intel and Apple Silicon, macOS 11 or later. It installs the VST3, the Audio
  Unit (Logic, GarageBand). It is not signed with an Apple developer account, so the first time macOS
  blocks it: open *System Settings > Privacy & Security* and click *Open Anyway*.
- **UltimateFX-Linux** (from *Build*): unpack `UltimateFX-Linux.tar.gz` and run `./install.sh`. The VST3 goes to `~/.vst3/Umberfield Audio`.
  `./install.sh --uninstall` removes it. Built on Ubuntu 24.04 (needs glibc 2.39 or later).

## Bookends

The strip along the bottom puts the two amplifiers of Umberto's hand-built pedal around the whole plugin: a MOSFET booster with a
fixed 5k resistor in front and a Fetzer Valve JFET stage behind, with a volume knob ahead of the JFET. It is off by default and then a plain wire, so songs
saved before it sound the same. **Volume** at 0 dB is as loud as without Bookends; higher is louder and warmer. Switched on, the
two stages add about one sample of delay (0.02 ms), which is not reported to the host. Factory presets leave the strip as it is.
