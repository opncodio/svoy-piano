# Svoy Piano

Svoy Piano is a C++ desktop synthesizer that plays flute-like tones from your computer keyboard. It supports up to eight simultaneous voices for playing chords.

## About the project

Svoy Piano is part of Svoy DAW, an educational project about building audio software live on stream.

## Build and run

You need a C++17 compiler, CMake 3.16 or later, and the GLFW 3 development package. The project includes the miniaudio header for audio playback.

From the project directory, configure and build the `synth` executable:

```sh
cmake -S . -B build
cmake --build build --config Release
```

For a single-configuration build on Linux or macOS, run `./build/synth`. With the Visual Studio generator on Windows, run `.\build\Release\synth.exe` from PowerShell.

### Windows (MSYS2 UCRT64)

Open the **MSYS2 UCRT64** shell and install the build tools and GLFW:

```sh
pacman -S --needed mingw-w64-ucrt-x86_64-gcc mingw-w64-ucrt-x86_64-cmake \
  mingw-w64-ucrt-x86_64-ninja mingw-w64-ucrt-x86_64-glfw
```

From the project directory in the same shell, build and run:

```sh
cmake -S . -B build-ucrt64 -G Ninja -DCMAKE_BUILD_TYPE=Release
cmake --build build-ucrt64
./build-ucrt64/synth.exe
```

## Controls

Click the **Flute Synth (8 Voices)** window to give it keyboard focus. Hold a note key to play and release it to let the sound fade out.

| Key | A | Z | S | X | D | C | F | V | G | B | H | N | J | M | K |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| Note | B3 | C4 | C#4 | D4 | D#4 | E4 | F4 | F#4 | G4 | G#4 | A4 | A#4 | B4 | C5 | C#5 |

- **Up / Down** raises or lowers the keyboard by one octave, up to two octaves in either direction.
- **Esc** closes the synthesizer.

## License

Svoy Piano is licensed under the [MIT License](LICENSE). The bundled [miniaudio header](miniaudio.h) carries its own license terms.
