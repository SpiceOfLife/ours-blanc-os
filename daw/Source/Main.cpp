// ours-blanc Studio for ours-blanc OS: a DAW with the ours-blanc gadgets (OURS-BLANC 37, PB-100) and effects.
//   ours-blanc-studio              full screen (the kiosk)
//   ours-blanc-studio --window     in a window (development)
//   ours-blanc-studio --snapshot F [--seconds S] [--view V]   play the demo, save a picture of the screen to F, quit
//   ours-blanc-studio --render F [--seconds S]     render the demo offline (no display, no audio device) to a WAV
#include <juce_gui_extra/juce_gui_extra.h>
#include "Engine.h"
#include "UI.h"

namespace ob { bool standaloneInputOn() { return false; } }   // (OURS-BLANC 37's editor asks; Studio records itself)

namespace obs
{
class MainWindow : public juce::DocumentWindow
{
public:
    MainWindow (Engine& e, bool windowed)
        : DocumentWindow ("ours-blanc Studio", ui::bg, windowed ? DocumentWindow::allButtons : 0)
    {
        setUsingNativeTitleBar (windowed);
        setContentOwned (new MainComponent (e), false);
        setResizable (windowed, false);
        if (windowed) centreWithSize (1440, 900);
        else
        {
            setTitleBarHeight (0);
            auto area = juce::Desktop::getInstance().getDisplays().getPrimaryDisplay()->totalArea;
            setBounds (area);
            juce::Desktop::getInstance().setKioskModeComponent (this, false);
        }
        setVisible (true);
    }
    void closeButtonPressed() override { juce::JUCEApplicationBase::quit(); }
};

class App : public juce::JUCEApplication
{
public:
    const juce::String getApplicationName() override { return "ours-blanc Studio"; }
    const juce::String getApplicationVersion() override { return OBS_VERSION; }
    bool moreThanOneInstanceAllowed() override { return true; }   // (the launcher keeps one window; --render runs beside it)

    void initialise (const juce::String& cmd) override
    {
        auto args = juce::StringArray::fromTokens (cmd, true);
        engine = std::make_unique<Engine>();
        if (args.contains ("--selftest")) { selftest(); return; }
        const int ri = args.indexOf ("--render");
        if (ri >= 0 && ri + 1 < args.size())
        {   // offline: the demo through the whole engine (instruments, inserts, sends, master) into a WAV
            const int ti = args.indexOf ("--seconds");
            const double secs = ti >= 0 && ti + 1 < args.size() ? args[ti + 1].getDoubleValue() : 4.0;
            engine->deviceManager.closeAudioDevice();
            demo();
            const double sr = 48000; const int bs = 256;
            engine->prepare (sr, bs);
            engine->play();
            juce::AudioBuffer<float> out (2, bs);
            juce::WavAudioFormat wav;
            const juce::File f (args[ri + 1].unquoted());
            f.deleteFile();
            std::unique_ptr<juce::AudioFormatWriter> w (wav.createWriterFor (new juce::FileOutputStream (f), sr, 2, 24, {}, 0));
            float peak = 0;
            for (int done = 0; done < (int) (secs * sr); done += bs)
            {
                out.clear();
                engine->audioDeviceIOCallbackWithContext (nullptr, 0, out.getArrayOfWritePointers(), 2, bs, {});
                peak = juce::jmax (peak, out.getMagnitude (0, bs));
                w->writeFromAudioSampleBuffer (out, 0, bs);
            }
            w.reset();
            std::printf ("RENDER %s seconds=%.1f peak=%.3f position=%.2f\n", f.getFullPathName().toRawUTF8(), secs, peak, engine->position());
            std::fflush (stdout);
            juce::MessageManager::callAsync ([] { quit(); });
            return;
        }
        window = std::make_unique<MainWindow> (*engine, args.contains ("--window") || args.contains ("--snapshot"));
        if (args.contains ("--alert-test"))   // (a dialog over the full-screen window, for compositor tests)
            juce::Timer::callAfterDelay (1500, [this] { if (auto* mc = dynamic_cast<MainComponent*> (window->getContentComponent())) mc->alert ("Alert test", "Tap OK."); });
        const int si = args.indexOf ("--snapshot");
        if (si >= 0 && si + 1 < args.size())
        {
            const juce::File out (args[si + 1].unquoted());
            const int ti = args.indexOf ("--seconds");
            const int secs = ti >= 0 && ti + 1 < args.size() ? args[ti + 1].getIntValue() : 3;
            demo();
            const int vi = args.indexOf ("--view");
            if (vi >= 0 && vi + 1 < args.size())
                if (auto* mc = dynamic_cast<MainComponent*> (window->getContentComponent())) mc->showView (args[vi + 1]);
            engine->play();
            juce::Timer::callAfterDelay (secs * 1000, [this, out]
            {
                auto* c = window->getContentComponent();
                c->setSize (1440, 900);
                auto img = c->createComponentSnapshot (c->getLocalBounds(), true, 1.0f);
                juce::FileOutputStream os (out);
                if (os.openedOk()) { os.setPosition (0); os.truncate(); juce::PNGImageFormat().writeImageToStream (img, os); }
                std::printf ("SNAPSHOT %s position=%.2f device=%s tracks=%d\n", out.getFullPathName().toRawUTF8(),
                             engine->position(), engine->deviceSummary().toRawUTF8(), (int) engine->tracks.size());
                std::fflush (stdout);
                quit();
            });
        }
    }

    // Records a MIDI phrase into the OURS-BLANC 37 track and a 440 Hz input into the audio track, offline, then saves
    // and reloads the project. Prints SELFTEST ok|fail with what it found.
    void selftest()
    {
        engine->deviceManager.closeAudioDevice();
        auto dir = juce::File::createTempFile ("obs-selftest");
        dir.createDirectory();
        engine->projectFolder = dir; engine->projectName = "Selftest";
        const double sr = 48000; const int bs = 256;
        engine->prepare (sr, bs);
        engine->metronome = false;
        // FM-4 on its own: one chord, offline
        float fmPeak = 0;
        if (auto* t = engine->addTrack (TrackType::instrument, "fm4"); t != nullptr && t->instrument != nullptr)
        {
            juce::AudioBuffer<float> b (2, 4800); juce::MidiBuffer m;
            for (int nn : { 60, 64, 67 }) m.addEvent (juce::MidiMessage::noteOn (1, nn, 0.9f), 0);
            t->instrument->prepareToPlay (sr, 4800);
            for (int k = 0; k < 5; ++k) { b.clear(); t->instrument->processBlock (b, m); m.clear(); fmPeak = juce::jmax (fmPeak, b.getMagnitude (0, 4800)); }
        }
        engine->prepare (sr, bs);
        engine->selectedTrack = 0;
        engine->tracks[0]->armed = true;
        engine->tracks[2]->armed = true;
        engine->record (true);
        juce::AudioBuffer<float> in (2, bs), out (2, bs);
        double ph = 0; float peak = 0;
        auto run = [&] (int blocks)
        {
            for (int b = 0; b < blocks; ++b)
            {
                for (int i = 0; i < bs; ++i) { const float v = 0.5f * (float) std::sin (ph); ph += juce::MathConstants<double>::twoPi * 440 / sr; in.setSample (0, i, v); in.setSample (1, i, v); }
                out.clear();
                engine->audioDeviceIOCallbackWithContext (in.getArrayOfReadPointers(), 2, out.getArrayOfWritePointers(), 2, bs, {});
                peak = juce::jmax (peak, out.getMagnitude (0, bs));
            }
        };
        auto send = [&] (const juce::MidiMessage& m) { engine->handleIncomingMidiMessage (nullptr, m.withTimeStamp (juce::Time::getMillisecondCounterHiRes() * 0.001)); };
        run (40);
        for (int n : { 60, 64, 67, 72 }) { send (juce::MidiMessage::noteOn (1, n, 0.9f)); run (60); send (juce::MidiMessage::noteOff (1, n)); run (20); }
        run (100);
        engine->stop();
        juce::String err;
        size_t midiNotes = 0, audioClips = 0; double audioSecs = 0;
        for (auto& c : engine->tracks[0]->clips) midiNotes += c->notes.size();
        for (auto& c : engine->tracks[2]->clips) if (c->isAudio()) { ++audioClips; audioSecs = c->audio->getNumSamples() / sr; }
        const bool saved = engine->save (err);
        const bool loaded = saved && engine->load (dir, err);
        size_t notesAfter = 0, audioAfter = 0;
        if (loaded)
        {
            for (auto& c : engine->tracks[0]->clips) notesAfter += c->notes.size();
            for (auto& c : engine->tracks[2]->clips) audioAfter += c->isAudio() ? 1 : 0;
        }
        bool fmAfter = false;
        for (auto& t : engine->tracks) fmAfter |= t->instrumentId == "fm4" && t->instrument != nullptr;
        const bool ok = fmPeak > 0.01f && fmAfter && midiNotes == 4 && audioClips == 1 && audioSecs > 1.0 && loaded && notesAfter == 4 && audioAfter == 1 && peak > 0.01f;
        std::printf ("SELFTEST %s fm4-peak=%.3f fm4-reloaded=%d midi-notes=%d audio-clips=%d audio-seconds=%.2f peak=%.3f saved=%d reloaded=%d notes-after=%d audio-after=%d %s\n",
                     ok ? "ok" : "fail", fmPeak, (int) fmAfter, (int) midiNotes, (int) audioClips, audioSecs, peak, saved, loaded, (int) notesAfter, (int) audioAfter, err.toRawUTF8());
        std::fflush (stdout);
        dir.deleteRecursively();
        setApplicationReturnValue (ok ? 0 : 1);
        juce::MessageManager::callAsync ([] { quit(); });
    }

    void demo()
    {   // a bar of PB-100 and OURS-BLANC 37, so the snapshot shows (and the test hears) something
        const juce::ScopedLock sl (engine->lock);
        for (auto& t : engine->tracks)
        {
            if (t->type != TrackType::instrument) continue;
            auto c = std::make_shared<Clip>();
            c->start = 0; c->length = 16; c->name = "Demo";
            const int root = t->instrumentId == "pb100" ? 36 : 60;
            for (int i = 0; i < 16; ++i)
                c->notes.push_back ({ i * 1.0, 0.5, root + (i % 4 == 3 ? 7 : (i % 2 ? 3 : 0)), 0.8f });
            t->clips.push_back (c);
        }
    }

    void shutdown() override { window.reset(); engine.reset(); }
    void systemRequestedQuit() override { quit(); }

private:
    std::unique_ptr<Engine> engine;
    std::unique_ptr<MainWindow> window;
};
} // namespace obs

START_JUCE_APPLICATION (obs::App)
