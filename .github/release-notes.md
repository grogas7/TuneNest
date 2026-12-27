## Windows 10 and 11, 64-bit

Unpack **`TuneNest-VST3-Windows-@VERSION@.zip`**, copy the whole `TuneNest.vst3` folder to `C:\Program Files\Common Files\VST3`, and rescan plugins in your DAW.

The plugin is not signed yet.

## macOS 13 and later

**`TuneNest-VST3-macOS-@VERSION@.zip`** is added here once it is built, which can take a while. If it is missing, the build failed or GitHub had no Mac free. Copy `TuneNest.vst3` to `~/Library/Audio/Plug-Ins/VST3`. It is built and tested automatically, but nobody has tried it in a DAW yet, and it is not notarized, so macOS may refuse to load it.

## Source code

TuneNest is free software under the [GNU Affero General Public License, version 3](https://github.com/grogas7/TuneNest/blob/v@VERSION@/LICENSE). The source code of this version is attached below. It was built with [JUCE @JUCE@](https://github.com/juce-framework/JUCE/tree/@JUCE@), which the build downloads. Other software in it is listed in [THIRD-PARTY-NOTICES.txt](https://github.com/grogas7/TuneNest/blob/v@VERSION@/THIRD-PARTY-NOTICES.txt).
