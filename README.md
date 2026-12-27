# TuneNest

TuneNest is a monophonic tuner plugin in VST3 format (64-bit), built with
[JUCE](https://juce.com) 8.0.18.

It is VST3 only: there is no VST2 build, and the VST2 SDK is not used.

## Features

- Shows the note, octave, frequency and distance in cents, from 35 Hz to 1500 Hz.
- **A4 reference:** 430 to 450 Hz, 440 Hz by default.
- **Sensitivity:** how quiet a signal may be and still be tuned.
- **Mute output:** on by default. Turn it off to let the audio through unchanged.

## Building

You need CMake 3.22 or later, Ninja and a C++20 compiler. On Windows, run these
in the "x64 Native Tools Command Prompt" of Visual Studio, which has all three.
The first run downloads JUCE.

```
cmake --preset release
cmake --build --preset release
ctest --preset release
```

The plugin is then in `build/release/TuneNest_artefacts/Release/VST3/TuneNest.vst3`.
Use `debug` in place of `release` for a debug build.

## Installing on Windows

Copy the whole `TuneNest.vst3` folder to `C:\Program Files\Common Files\VST3`,
then rescan plugins in your DAW.

## Limitations

- **Range:** about 35 Hz to 1500 Hz. The low B of a five-string bass (30.9 Hz) is
  too low.
- **One note at a time:** a chord shows "No pitch" or a guess.
- **Stereo:** the two channels are added together, so signals of opposite phase
  cancel out.
- **Window:** its size is fixed, and the pitch is only analysed while it is open.
- **Format:** VST3 only. There is no standalone app.
- **Testing:** only built and tested on Windows. Steinberg's VST3 validator and
  pluginval have not been run.

## License

TuneNest is licensed under the GNU Affero General Public License v3.0
(AGPLv3). See [LICENSE](LICENSE). JUCE is used under its AGPLv3 option.
