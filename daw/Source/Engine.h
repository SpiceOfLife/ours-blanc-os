// ours-blanc Studio's engine: the project (tracks, clips), the transport, recording, the mixer.
// The audio thread owns the playhead; the UI edits the project under `lock` (the audio thread only try-locks it).
#pragma once
#include <juce_audio_utils/juce_audio_utils.h>
#include "FxProcessor.h"

namespace obs
{
struct Note { double beat = 0, length = 0.25; int pitch = 60; float velocity = 0.8f; };

struct Clip
{
    double start = 0, length = 4;                       // beats
    juce::String name;
    std::vector<Note> notes;                            // MIDI clip (beats relative to start)
    std::shared_ptr<juce::AudioBuffer<float>> audio;    // audio clip, at the engine's rate
    juce::String file;                                  // its WAV (relative to the project folder)
    bool isAudio() const { return audio != nullptr; }
};

enum class TrackType { instrument, audio };

struct Track
{
    int id = 0;
    juce::String name;
    TrackType type = TrackType::instrument;
    juce::Colour colour;
    juce::String instrumentId;                          // "ob37", "pb100", or a plug-in's file
    std::unique_ptr<juce::AudioProcessor> instrument;
    std::unique_ptr<FxProcessor> insert;
    std::atomic<bool> insertOn { false };
    std::vector<std::shared_ptr<Clip>> clips;
    std::atomic<float> volume { 0.8f }, pan { 0.0f }, sendReverb { 0.0f }, sendDelay { 0.0f };
    std::atomic<bool> mute { false }, solo { false }, armed { false };
    int inputPair = 0;                                  // audio tracks: inputs 2*pair, 2*pair+1
    std::atomic<float> peakL { 0 }, peakR { 0 };
    // audio thread
    juce::AudioBuffer<float> buf;
    juce::MidiBuffer midi;
    std::unique_ptr<juce::AudioFormatWriter::ThreadedWriter> recorder;
    juce::File recordFile;
};

class Engine : public juce::AudioIODeviceCallback, public juce::MidiInputCallback, public juce::ChangeBroadcaster,
               private juce::Timer
{
public:
    Engine();
    ~Engine() override;

    juce::AudioDeviceManager deviceManager;
    juce::CriticalSection lock;                         // the project's structure
    std::vector<std::unique_ptr<Track>> tracks;

    // transport (UI side)
    void play();
    void stop();
    void togglePlay() { playing.load() ? stop() : play(); }
    void record (bool on);
    void setPosition (double beats);
    double position() const { return uiPosition.load(); }
    bool isPlaying() const { return playing.load(); }
    bool isRecording() const { return recording.load(); }
    std::atomic<double> bpm { 120.0 };
    std::atomic<bool> metronome { true }, loop { false };
    std::atomic<double> loopStart { 0 }, loopEnd { 16 };
    std::atomic<float> masterVolume { 0.9f }, masterPeakL { 0 }, masterPeakR { 0 };
    std::atomic<int> selectedTrack { -1 };              // index: the live MIDI keyboard plays it

    // tracks
    Track* addTrack (TrackType t, const juce::String& instrumentId);
    void removeTrack (int index);
    std::unique_ptr<juce::AudioProcessor> createInstrument (const juce::String& id, juce::String& error);
    juce::StringArray instrumentChoices() const;        // "ob37", "pb100", VST3 files
    static juce::String instrumentName (const juce::String& id);
    juce::AudioPluginFormatManager formats;
    juce::KnownPluginList plugins;
    void scanPlugins();
    FxProcessor reverbReturn { FxProcessor::Mode::reverbReturn }, delayReturn { FxProcessor::Mode::delayReturn };

    // project
    juce::File projectFolder;
    juce::String projectName;
    void newProject();
    bool save (juce::String& error);
    bool load (const juce::File& folder, juce::String& error);
    static juce::File projectsRoot();
    bool importAudio (int trackIndex, const juce::File& f, double atBeat);

    double sampleRate() const { return rate; }
    int midiInputsOpen() const { return openInputs.size(); }
    juce::String deviceSummary() const;

    void audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                           const juce::AudioIODeviceCallbackContext&) override;
    void audioDeviceAboutToStart (juce::AudioIODevice*) override;
    void prepare (double sampleRate, int blockSize);   // (also for offline rendering)
    void audioDeviceStopped() override;
    void handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage&) override;

private:
    void timerCallback() override;                      // MIDI hot-plug, finishing recordings
    void prepareTrack (Track& t);
    void renderSegment (const float* const* in, int numIn, int offset, int n, double beat0, double beatsPerSample);
    void finishRecording();
    juce::Colour nextColour();

    double rate = 48000; int blockSize = 512;
    std::atomic<bool> playing { false }, recording { false }, allNotesOff { false };
    double playhead = 0;                                // beats, audio thread
    std::atomic<double> uiPosition { 0 }, jumpTo { -1 };
    double recordStartBeat = 0;
    juce::MidiMessageCollector live;
    juce::MidiBuffer liveBlock;
    juce::AudioBuffer<float> mixBuf, revBuf, dlyBuf;
    double clickPhase = 0; int clickLeft = 0; double clickFreq = 1000;
    juce::TimeSliceThread writerThread { "ours-blanc Studio recorder" };
    juce::OwnedArray<juce::MidiInput> openInputs;
    juce::StringArray openIds;
    struct RecNote { int track; double beat; juce::MidiMessage msg; };
    juce::SpinLock recLock;
    std::vector<RecNote> recNotes;
    int nextId = 1, colourIndex = 0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (Engine)
};
} // namespace obs
