# TuneNest

TuneNest is a monophonic tuner plugin in VST3 format (64-bit), built with
[JUCE](https://juce.com) 8.0.18. The current version is 0.1.0.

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

## Installing

Released versions are on the
[releases page](https://github.com/grogas7/TuneNest/releases), one ZIP for each
platform.

- **Windows:** copy the whole `TuneNest.vst3` folder to
  `C:\Program Files\Common Files\VST3`.
- **macOS:** copy `TuneNest.vst3` to `~/Library/Audio/Plug-Ins/VST3`. It is not
  notarized, so macOS may refuse to load it.

Then rescan plugins in your DAW.

## Limitations

- **Range:** about 35 Hz to 1500 Hz. The low B of a five-string bass (30.9 Hz) is
  too low.
- **One note at a time:** a chord shows "No pitch" or a guess.
- **Stereo:** the two channels are added together, so signals of opposite phase
  cancel out.
- **Window:** its size is fixed, and the pitch is only analysed while it is open.
- **Format:** VST3 only. There is no standalone app.
- **Testing:** only tried in a DAW on Windows. The macOS version is only built and
  tested by CI. Steinberg's VST3 validator and pluginval have not been run.

## Making a release

1. Set the version in `CMakeLists.txt` and at the top of this file, and commit.
2. Tag that commit with the same version and push the tag, for example `v0.1.0`.

GitHub then builds and tests it, and publishes a release with the Windows ZIP. The
macOS ZIP is added later, if GitHub has a Mac free to build it. To make the ZIP
yourself, in `dist/`:

```
cmake --build --preset release --target package
```

## License

TuneNest is licensed under the GNU Affero General Public License v3.0
(AGPLv3). See [LICENSE](LICENSE). JUCE is used under its AGPLv3 option.
The other software in the plugin is listed in
[THIRD-PARTY-NOTICES.txt](THIRD-PARTY-NOTICES.txt).
