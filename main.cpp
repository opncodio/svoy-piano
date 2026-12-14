#define MINIAUDIO_IMPLEMENTATION
#include "miniaudio.h"
#include <GLFW/glfw3.h>

#include <atomic>
#include <cmath>
#include <cstdlib>
#include <iostream>
#include <algorithm>

constexpr int MAX_VOICES = 8;
constexpr float MASTER_VOLUME = 0.25f; // Master volume (25%)

struct Voice {
    std::atomic<int> key{-1};           // GLFW key code (-1 when the voice is free)
    std::atomic<float> freq{0.0f};      // Note frequency
    std::atomic<float> targetAmp{0.0f}; // 1.0 = pressed, 0.0 = released

    // Voice state (used only by the audio thread)
    float currentAmp = 0.0f;
    float phase = 0.0f;
    float noteTime = 0.0f;              // Time since the note started
    
    // State variables for the breath noise filter
    float bpLow = 0.0f;
    float bpBand = 0.0f;
};

Voice voices[MAX_VOICES];
std::atomic<int> octaveShift{0};

// Fast white noise generator with a range of -1.0 to +1.0
inline float whiteNoise() {
    return ((float)std::rand() / (float)RAND_MAX) * 2.0f - 1.0f;
}

// Return the base frequency for a key
float getBaseFrequency(int key) {
    switch (key) {
        case GLFW_KEY_A: return 246.94f; // B3
        case GLFW_KEY_Z: return 261.63f; // C4
        case GLFW_KEY_S: return 277.18f; // C#4
        case GLFW_KEY_X: return 293.66f; // D4
        case GLFW_KEY_D: return 311.13f; // D#4
        case GLFW_KEY_C: return 329.63f; // E4
        case GLFW_KEY_F: return 349.23f; // F4
        case GLFW_KEY_V: return 369.99f; // F#4
        case GLFW_KEY_G: return 392.00f; // G4
        case GLFW_KEY_B: return 415.30f; // G#4
        case GLFW_KEY_H: return 440.00f; // A4
        case GLFW_KEY_N: return 466.16f; // A#4
        case GLFW_KEY_J: return 493.88f; // B4
        case GLFW_KEY_M: return 523.25f; // C5
        case GLFW_KEY_K: return 554.37f; // C#5
        default: return 0.0f;
    }
}

// Generate one sample of the flute sound
float renderFluteVoice(Voice& v, float baseFreq, float sampleRate) {
    const float twoPi = 6.28318530718f;
    v.noteTime += 1.0f / sampleRate;

    // 1. Slight pitch glide during the first 40 ms of the breath (pitch envelope)
    float pitchAttack = 1.0f - 0.015f * std::exp(-v.noteTime * 40.0f);

    // 2. Vibrato (5.2 Hz LFO) fades in after 0.25 seconds
    float vibratoAmount = std::min(std::max((v.noteTime - 0.15f) / 0.35f, 0.0f), 1.0f) * 0.007f;
    float lfo = std::sin(twoPi * 5.2f * v.noteTime);
    
    float instFreq = baseFreq * pitchAttack * (1.0f + lfo * vibratoAmount);

    // 3. Main tone: sine wave with a soft second harmonic (octave) and a faint third harmonic
    float body = std::sin(v.phase) 
               + 0.14f * std::sin(2.0f * v.phase)
               + 0.03f * std::sin(3.0f * v.phase);

    // Slight tremolo from fluctuations in breath pressure
    body *= (1.0f + 0.04f * lfo);

    // 4. Filtered breath noise simulates airflow striking the labium edge
    float rawNoise = whiteNoise();
    // State-variable band-pass filter centered around 2200 Hz
    float f = 2.0f * std::sin(3.14159265f * 2200.0f / sampleRate);
    float q = 0.35f; // Passband width
    v.bpLow  += f * v.bpBand;
    float high = rawNoise - v.bpLow - q * v.bpBand;
    v.bpBand += f * high;

    // Burst of air at the attack, followed by a faint hiss throughout the note
    float breathEnv = 0.35f * std::exp(-v.noteTime * 22.0f) + 0.06f;
    float breathSound = v.bpBand * breathEnv;

    // Advance the phase
    v.phase += twoPi * instFreq / sampleRate;
    if (v.phase >= twoPi) v.phase -= twoPi;

    return (body + breathSound) * v.currentAmp;
}

// Audio callback
void data_callback(ma_device* pDevice, void* pOutput, const void* pInput, ma_uint32 frameCount) {
    float* out = (float*)pOutput;
    const float sampleRate = (float)pDevice->sampleRate;

    // The flute has a softer attack than the synth (~60–70 ms) and a ~40 ms release
    const float attackRate  = 0.0005f;
    const float releaseRate = 0.0006f;

    for (ma_uint32 i = 0; i < frameCount; ++i) {
        float mix = 0.0f;

        for (int v = 0; v < MAX_VOICES; ++v) {
            float target = voices[v].targetAmp.load(std::memory_order_relaxed);
            float freq   = voices[v].freq.load(std::memory_order_relaxed);

            float rate = (target > voices[v].currentAmp) ? attackRate : releaseRate;
            voices[v].currentAmp += (target - voices[v].currentAmp) * rate;

            if (voices[v].currentAmp > 0.0001f && freq > 0.0f) {
                mix += renderFluteVoice(voices[v], freq, sampleRate);
            } else if (target == 0.0f) {
                // Reset the voice state after the release
                voices[v].currentAmp = 0.0f;
                voices[v].phase = 0.0f;
                voices[v].noteTime = 0.0f;
                voices[v].bpLow = 0.0f;
                voices[v].bpBand = 0.0f;
                voices[v].key.store(-1, std::memory_order_relaxed);
            }
        }

        // Apply the master volume and softly limit peaks when playing chords
        float finalSample = std::tanh(mix * MASTER_VOLUME);

        out[i * 2]     = finalSample;
        out[i * 2 + 1] = finalSample;
    }
}

// Keyboard callback
void key_callback(GLFWwindow* window, int key, int scancode, int action, int mods) {
    if (action == GLFW_PRESS) {
        if (key == GLFW_KEY_ESCAPE) {
            glfwSetWindowShouldClose(window, true);
            return;
        }
        if (key == GLFW_KEY_UP) {
            int shift = octaveShift.load();
            if (shift < 2) octaveShift.store(shift + 1);
            std::cout << "Octave shift: " << octaveShift.load() << std::endl;
            return;
        }
        if (key == GLFW_KEY_DOWN) {
            int shift = octaveShift.load();
            if (shift > -2) octaveShift.store(shift - 1);
            std::cout << "Octave shift: " << octaveShift.load() << std::endl;
            return;
        }

        float baseFreq = getBaseFrequency(key);
        if (baseFreq <= 0.0f) return;

        float freq = baseFreq * std::pow(2.0f, (float)octaveShift.load());

        // 1. Check whether the key is already sounding (for example, on a repeated press)
        for (int v = 0; v < MAX_VOICES; ++v) {
            if (voices[v].key.load() == key) {
                voices[v].freq.store(freq);
                voices[v].targetAmp.store(1.0f);
                return;
            }
        }

        // 2. Find a free voice
        for (int v = 0; v < MAX_VOICES; ++v) {
            if (voices[v].key.load() == -1) {
                voices[v].key.store(key);
                voices[v].freq.store(freq);
                voices[v].targetAmp.store(1.0f);
                return;
            }
        }

        // 3. Reuse the quietest voice if all eight are in use
        int quietestVoice = 0;
        for (int v = 1; v < MAX_VOICES; ++v) {
            if (voices[v].targetAmp.load() < voices[quietestVoice].targetAmp.load()) {
                quietestVoice = v;
            }
        }
        voices[quietestVoice].key.store(key);
        voices[quietestVoice].freq.store(freq);
        voices[quietestVoice].targetAmp.store(1.0f);

    } else if (action == GLFW_RELEASE) {
        for (int v = 0; v < MAX_VOICES; ++v) {
            if (voices[v].key.load() == key) {
                voices[v].targetAmp.store(0.0f);
            }
        }
    }
}

int main() {
    ma_device_config config = ma_device_config_init(ma_device_type_playback);
    config.playback.format   = ma_format_f32;
    config.playback.channels = 2;
    config.sampleRate        = 48000;
    config.dataCallback      = data_callback;
    config.periodSizeInMilliseconds = 10;

    ma_device device;
    if (ma_device_init(NULL, &config, &device) != MA_SUCCESS) {
        std::cerr << "Failed to initialize audio!" << std::endl;
        return -1;
    }
    ma_device_start(&device);

    if (!glfwInit()) return -1;
    GLFWwindow* window = glfwCreateWindow(450, 220, "Flute Synth (8 Voices)", NULL, NULL);
    if (!window) {
        glfwTerminate();
        return -1;
    }
    glfwSetKeyCallback(window, key_callback);

    std::cout << "Flute synthesizer started!\n"
              << "Keys: A, Z, S, X, D, C, F, V, G, B, H, N, J, M, K\n"
              << "Up/Down arrows: shift octave\n"
              << "Esc: exit\n";

    while (!glfwWindowShouldClose(window)) {
        glfwWaitEvents();
    }

    glfwDestroyWindow(window);
    glfwTerminate();
    ma_device_uninit(&device);
    return 0;
}
