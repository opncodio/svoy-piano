# Svoy Piano

Svoy Piano is a C++ desktop synthesizer that plays flute-like tones from your computer keyboard. It supports up to eight simultaneous voices for playing chords.

## Build and run

You need a C++17 compiler, CMake 3.16 or later, and the GLFW 3 development package. The project includes the miniaudio header for audio playback.

From the project directory, configure and build the `synth` executable:

```sh
cmake -S . -B build
cmake --build build --config Release
```

For a single-configuration build on Linux or macOS, run `./build/synth`. With the Visual Studio generator on Windows, run `.\build\Release\synth.exe` from PowerShell.

## Controls

Click the **Flute Synth (8 Voices)** window to give it keyboard focus. Hold a note key to play and release it to let the sound fade out.

| Key | A | Z | S | X | D | C | F | V | G | B | H | N | J | M | K |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Note | B3 | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 | G#4 | A4 | A#4 | B4 | C5 | C#5 |

- **Up / Down** raises or lowers the keyboard by one octave, up to two octaves in either direction.
- **Esc** closes the synthesizer.
