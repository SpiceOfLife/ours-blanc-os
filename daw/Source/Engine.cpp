#include "Engine.h"
#include "Pb100.h"
#include "Fm4.h"
#include "Processor.h"   // OURS-BLANC 37 (third_party/ob37/apple/app)

namespace obs
{
namespace
{
const juce::Colour palette[] { juce::Colour (0xff0a84ff), juce::Colour (0xffff9f0a), juce::Colour (0xff30d158),
                               juce::Colour (0xffbf5af2), juce::Colour (0xffff375f), juce::Colour (0xff64d2ff),
                               juce::Colour (0xffffd60a), juce::Colour (0xffac8e68) };

juce::File settingsFile() { return juce::File::getSpecialLocation (juce::File::userApplicationDataDirectory)
                                       .getChildFile ("ours-blanc Studio").getChildFile ("audio-device.xml"); }

std::shared_ptr<juce::AudioBuffer<float>> readAudio (const juce::File& f, double targetRate)
{
    juce::AudioFormatManager fm; fm.registerBasicFormats();
    std::unique_ptr<juce::AudioFormatReader> r (fm.createReaderFor (f));
    if (r == nullptr || r->lengthInSamples <= 0) return nullptr;
    const int n = (int) juce::jmin<juce::int64> (r->lengthInSamples, (juce::int64) (r->sampleRate * 60 * 20));
    juce::AudioBuffer<float> src (2, n);
    r->read (&src, 0, n, 0, true, true);
    if (r->numChannels == 1) src.copyFrom (1, 0, src, 0, 0, n);
    if (std::abs (r->sampleRate - targetRate) < 1) return std::make_shared<juce::AudioBuffer<float>> (std::move (src));
    const double ratio = r->sampleRate / targetRate;
    const int m = (int) (n / ratio);
    auto out = std::make_shared<juce::AudioBuffer<float>> (2, m);
    for (int c = 0; c < 2; ++c)
    {
        juce::LagrangeInterpolator li;
        li.process (ratio, src.getReadPointer (c), out->getWritePointer (c), m);
    }
    return out;
}
} // namespace

Engine::Engine()
{
    formats.addDefaultFormats();
    writerThread.startThread (juce::Thread::Priority::high);
    juce::String err;
    std::unique_ptr<juce::XmlElement> saved;
    if (settingsFile().existsAsFile()) saved = juce::XmlDocument::parse (settingsFile());
    err = deviceManager.initialise (16, 2, saved.get(), true);
    if (saved == nullptr)
    {   // prefer JACK (PipeWire's): low latency, and the browser's sound keeps working next to it
        for (auto* t : deviceManager.getAvailableDeviceTypes())
            if (t->getTypeName() == "JACK")
            {
                t->scanForDevices();
                if (! t->getDeviceNames().isEmpty()) deviceManager.setCurrentAudioDeviceType ("JACK", true);
            }
    }
    deviceManager.addAudioCallback (this);
    {
        juce::StringArray types;
        for (auto* t : deviceManager.getAvailableDeviceTypes()) { t->scanForDevices(); types.add (t->getTypeName() + "(" + juce::String (t->getDeviceNames().size()) + ")"); }
        const auto line = "ours-blanc Studio: device types " + types.joinIntoString (" ") + "; using " + deviceSummary()
                        + (err.isNotEmpty() ? " (" + err + ")" : juce::String());
        std::printf ("%s\n", line.toRawUTF8());
        std::fflush (stdout);
    }
    live.reset (48000);
    scanPlugins();
    newProject();
    startTimer (1500);
    timerCallback();
}

Engine::~Engine()
{
    stopTimer();
    if (auto xml = deviceManager.createStateXml())
    {
        settingsFile().getParentDirectory().createDirectory();
        xml->writeTo (settingsFile());
    }
    record (false);
    deviceManager.removeAudioCallback (this);
    for (auto* m : openInputs) m->stop();
    writerThread.stopThread (2000);
}

juce::File Engine::projectsRoot()
{
    return juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Projects");
}

juce::String Engine::deviceSummary() const
{
    if (auto* d = deviceManager.getCurrentAudioDevice())
        return d->getTypeName() + juce::String::fromUTF8 (" · ") + d->getName() + juce::String::fromUTF8 (" · ") + juce::String ((int) d->getCurrentSampleRate()) + juce::String::fromUTF8 (" Hz · ")
             + juce::String (d->getCurrentBufferSizeSamples()) + " frames";
    return "No audio device";
}

juce::Colour Engine::nextColour() { return palette[(size_t) (colourIndex++ % 8)]; }

// ------------------------------------------------------------------------------------------------ instruments
void Engine::scanPlugins()
{
    for (auto* f : formats.getFormats())
    {
        auto paths = f->getDefaultLocationsToSearch();
        paths.add (juce::File ("/opt/obos/plugins"));
        for (auto& file : f->searchPathsForPlugins (paths, true, false))
        {
            juce::OwnedArray<juce::PluginDescription> found;
            plugins.scanAndAddFile (file, true, found, *f);
        }
    }
}

juce::StringArray Engine::instrumentChoices() const
{
    juce::StringArray s { "ob37", "pb100", "fm4" };
    for (auto& d : plugins.getTypes())
        if (d.isInstrument && ! d.name.containsIgnoreCase ("OURS-BLANC 37")) s.add (d.createIdentifierString());
    return s;
}

juce::String Engine::instrumentName (const juce::String& id)
{
    if (id == "ob37") return "OURS-BLANC 37";
    if (id == "pb100") return "PB-100";
    if (id == "fm4") return "FM-4";
    if (id.isEmpty()) return "Audio";
    return id.upToFirstOccurrenceOf ("-", false, false).fromFirstOccurrenceOf ("-", false, false).isNotEmpty()
             ? id.fromFirstOccurrenceOf ("-", false, false).upToFirstOccurrenceOf ("-", false, false) : id;
}

std::unique_ptr<juce::AudioProcessor> Engine::createInstrument (const juce::String& id, juce::String& error)
{
    if (id == "ob37")
    {
        auto p = std::make_unique<OBProcessor>();
        if (! p->isOwner()) { error = "OURS-BLANC 37 is already on another track (one engine per Studio)."; return nullptr; }
        return p;
    }
    if (id == "pb100") return std::make_unique<Pb100Processor>();
    if (id == "fm4") return std::make_unique<Fm4Processor>();
    for (auto& d : plugins.getTypes())
        if (d.createIdentifierString() == id)
            return formats.createPluginInstance (d, rate, blockSize, error);
    error = "Plug-in not found: " + id;
    return nullptr;
}

void Engine::prepareTrack (Track& t)
{
    const int ch = 2;
    if (t.instrument != nullptr)
    {
        auto& p = *t.instrument;
        p.enableAllBuses();
        p.setPlayConfigDetails (p.getTotalNumInputChannels(), juce::jmax (2, p.getTotalNumOutputChannels()), rate, blockSize);
        p.setRateAndBufferSizeDetails (rate, blockSize);
        p.prepareToPlay (rate, blockSize);
    }
    if (t.insert == nullptr) t.insert = std::make_unique<FxProcessor>();
    t.insert->setPlayConfigDetails (2, 2, rate, blockSize);
    t.insert->prepareToPlay (rate, blockSize);
    const int instCh = t.instrument != nullptr ? juce::jmax (t.instrument->getTotalNumInputChannels(), t.instrument->getTotalNumOutputChannels()) : 0;
    t.buf.setSize (juce::jmax (ch, instCh), juce::jmax (blockSize, 8192));
    t.midi.ensureSize (4096);
}

Track* Engine::addTrack (TrackType type, const juce::String& instrumentId)
{
    auto t = std::make_unique<Track>();
    t->id = nextId++;
    t->type = type;
    t->colour = nextColour();
    t->instrumentId = type == TrackType::instrument ? instrumentId : juce::String();
    t->name = type == TrackType::audio ? "Audio " + juce::String (t->id) : instrumentName (instrumentId);
    if (type == TrackType::instrument)
    {
        juce::String err;
        t->instrument = createInstrument (instrumentId, err);
        if (t->instrument == nullptr) { juce::Logger::writeToLog (err); return nullptr; }
    }
    prepareTrack (*t);
    const juce::ScopedLock sl (lock);
    tracks.push_back (std::move (t));
    selectedTrack = (int) tracks.size() - 1;
    sendChangeMessage();
    return tracks.back().get();
}

void Engine::removeTrack (int index)
{
    std::unique_ptr<Track> gone;
    {
        const juce::ScopedLock sl (lock);
        if (index < 0 || index >= (int) tracks.size()) return;
        gone = std::move (tracks[(size_t) index]);
        tracks.erase (tracks.begin() + index);
        selectedTrack = juce::jmin (selectedTrack.load(), (int) tracks.size() - 1);
    }
    gone.reset();   // (outside the lock: a plug-in may take its time)
    sendChangeMessage();
}

// ------------------------------------------------------------------------------------------------ transport
void Engine::play() { playing = true; sendChangeMessage(); }

void Engine::stop()
{
    const bool wasRecording = recording.load();
    playing = false;
    allNotesOff = true;
    if (wasRecording) record (false);
    sendChangeMessage();
}

void Engine::setPosition (double beats)
{
    beats = juce::jmax (0.0, beats);
    jumpTo = beats;
    uiPosition = beats;
    sendChangeMessage();
}

void Engine::record (bool on)
{
    if (on == recording.load()) return;
    if (on)
    {
        auto dir = projectFolder.getChildFile ("audio");
        dir.createDirectory();
        const juce::ScopedLock sl (lock);
        for (auto& t : tracks)
            if (t->type == TrackType::audio && t->armed.load())
            {
                t->recordFile = dir.getNonexistentChildFile ("track" + juce::String (t->id) + "-take", ".wav");
                juce::WavAudioFormat wav;
                auto stream = std::make_unique<juce::FileOutputStream> (t->recordFile);
                if (! stream->openedOk()) continue;
                if (auto* w = wav.createWriterFor (stream.get(), rate, 2, 24, {}, 0))
                {
                    stream.release();
                    t->recorder = std::make_unique<juce::AudioFormatWriter::ThreadedWriter> (w, writerThread, 65536);
                }
            }
        {
            const juce::SpinLock::ScopedLockType rl (recLock);
            recNotes.clear();
            recNotes.reserve (8192);
        }
        recordStartBeat = uiPosition.load();
        recording = true;
        if (! playing.load()) play();
    }
    else
    {
        recording = false;
        finishRecording();
    }
    sendChangeMessage();
}

void Engine::finishRecording()
{
    const double endBeat = juce::jmax (recordStartBeat + 1.0, uiPosition.load());
    const double start = recordStartBeat;
    std::vector<RecNote> notes;
    {
        const juce::SpinLock::ScopedLockType rl (recLock);
        notes.swap (recNotes);
    }
    const juce::ScopedLock sl (lock);
    for (auto& t : tracks)
    {
        if (t->recorder != nullptr)
        {
            t->recorder.reset();   // flushes and closes the file
            if (auto data = readAudio (t->recordFile, rate))
            {
                auto c = std::make_shared<Clip>();
                c->start = start;
                c->length = data->getNumSamples() / rate * bpm.load() / 60.0;
                c->audio = data;
                c->file = t->recordFile.getRelativePathFrom (projectFolder);
                c->name = "Take";
                t->clips.push_back (c);
            }
        }
        if (t->type != TrackType::instrument) continue;
        std::shared_ptr<Clip> clip;
        double open[128]; std::fill (std::begin (open), std::end (open), -1.0);
        float vel[128] {};
        for (auto& r : notes)
        {
            if (r.track != t->id) continue;
            if (clip == nullptr)
            {
                clip = std::make_shared<Clip>();
                clip->start = std::floor (start / 4) * 4;
                clip->name = "Recording";
            }
            const int p = r.msg.getNoteNumber();
            if (r.msg.isNoteOn()) { open[p] = r.beat; vel[p] = r.msg.getFloatVelocity(); }
            else if (r.msg.isNoteOff() && open[p] >= 0)
            {
                clip->notes.push_back ({ open[p] - clip->start, juce::jmax (1.0 / 64, r.beat - open[p]), p, vel[p] });
                open[p] = -1;
            }
        }
        if (clip == nullptr) continue;
        for (int p = 0; p < 128; ++p)
            if (open[p] >= 0) clip->notes.push_back ({ open[p] - clip->start, juce::jmax (1.0 / 64, endBeat - open[p]), p, vel[p] });
        clip->length = juce::jmax (4.0, std::ceil ((endBeat - clip->start) / 4) * 4);
        t->clips.push_back (clip);
    }
    sendChangeMessage();
}

// ------------------------------------------------------------------------------------------------ audio
void Engine::audioDeviceAboutToStart (juce::AudioIODevice* d) { prepare (d->getCurrentSampleRate(), d->getCurrentBufferSizeSamples()); }

void Engine::prepare (double sampleRate, int block)
{
    const juce::ScopedLock sl (lock);
    rate = sampleRate;
    blockSize = block;
    live.reset (rate);
    const int maxN = juce::jmax (blockSize, 8192);
    mixBuf.setSize (2, maxN); revBuf.setSize (2, maxN); dlyBuf.setSize (2, maxN);
    for (auto* r : { &reverbReturn, &delayReturn })
    {
        r->setPlayConfigDetails (2, 2, rate, blockSize);
        r->prepareToPlay (rate, blockSize);
    }
    for (auto& t : tracks) prepareTrack (*t);
}

void Engine::audioDeviceStopped() {}

void Engine::handleIncomingMidiMessage (juce::MidiInput*, const juce::MidiMessage& m)
{
    if (m.isActiveSense() || m.isMidiClock()) return;
    live.addMessageToQueue (m);
}

void Engine::audioDeviceIOCallbackWithContext (const float* const* in, int numIn, float* const* out, int numOut, int n,
                                               const juce::AudioIODeviceCallbackContext&)
{
    juce::ScopedNoDenormals nd;
    for (int c = 0; c < numOut; ++c) if (out[c] != nullptr) juce::FloatVectorOperations::clear (out[c], n);
    liveBlock.clear();
    live.removeNextBlockOfMessages (liveBlock, n);
    const juce::ScopedTryLock sl (lock);
    if (! sl.isLocked() || n <= 0) return;
    if (mixBuf.getNumSamples() < n) return;   // (a device change is on its way)

    const double j = jumpTo.exchange (-1.0);
    if (j >= 0) { playhead = j; allNotesOff = true; }
    const bool run = playing.load();
    const double bps = bpm.load() / 60.0 / rate;
    for (auto* b : { &mixBuf, &revBuf, &dlyBuf }) b->clear (0, n);

    int done = 0;
    while (done < n)
    {
        int len = n - done;
        bool wrap = false;
        const double le = loopEnd.load(), ls = loopStart.load();
        if (run && loop.load() && le > ls + 0.25 && playhead < le && playhead + len * bps >= le)
        {
            len = juce::jlimit (1, n - done, (int) std::ceil ((le - playhead) / bps));
            wrap = true;
        }
        renderSegment (in, numIn, done, len, playhead, run ? bps : 0.0);
        if (run) playhead += len * bps;
        if (wrap && playhead >= le) { playhead = ls + (playhead - le); allNotesOff = true; }
        done += len;
    }

    for (auto [ret, b] : { std::pair { &reverbReturn, &revBuf }, std::pair { &delayReturn, &dlyBuf } })
    {
        ret->setTempo (bpm.load());
        juce::AudioBuffer<float> view (b->getArrayOfWritePointers(), 2, n);
        juce::MidiBuffer none;
        ret->processBlock (view, none);
        for (int c = 0; c < 2; ++c) mixBuf.addFrom (c, 0, *b, c, 0, n);
    }

    const float mv = masterVolume.load();
    float pk[2] {};
    for (int c = 0; c < 2; ++c)
    {
        auto* d = mixBuf.getWritePointer (c);
        for (int i = 0; i < n; ++i)
        {
            float v = d[i] * mv;
            const float a = std::abs (v);
            if (a > 0.9f) v = (v < 0 ? -1.0f : 1.0f) * (0.9f + 0.1f * std::tanh ((a - 0.9f) / 0.1f));
            d[i] = v;
            pk[c] = juce::jmax (pk[c], std::abs (v));
        }
        if (c < numOut && out[c] != nullptr) juce::FloatVectorOperations::copy (out[c], d, n);
    }
    masterPeakL = juce::jmax (pk[0], masterPeakL.load() * 0.9f);
    masterPeakR = juce::jmax (pk[1], masterPeakR.load() * 0.9f);
    uiPosition = playhead;
}

void Engine::renderSegment (const float* const* in, int numIn, int offset, int n, double b0, double bps)
{
    const double b1 = b0 + n * bps;
    const bool run = bps > 0;
    const bool rec = recording.load() && run;
    const bool offs = allNotesOff.exchange (false);
    const int sel = selectedTrack.load();
    bool anySolo = false;
    for (auto& t : tracks) anySolo |= t->solo.load();

    for (size_t ti = 0; ti < tracks.size(); ++ti)
    {
        auto& t = *tracks[ti];
        if (t.buf.getNumSamples() < n) continue;
        juce::AudioBuffer<float> buf (t.buf.getArrayOfWritePointers(), t.buf.getNumChannels(), n);
        buf.clear();
        t.midi.clear();

        if (t.type == TrackType::instrument)
        {
            if (offs)
                for (int ch = 1; ch <= 16; ++ch) { t.midi.addEvent (juce::MidiMessage::allNotesOff (ch), 0); t.midi.addEvent (juce::MidiMessage::allSoundOff (ch), 0); }
            if (run)
                for (auto& c : t.clips)
                {
                    if (c->isAudio() || c->start >= b1 || c->start + c->length <= b0) continue;
                    const double cEnd = c->start + c->length;
                    for (auto& nt : c->notes)
                    {
                        const double on = c->start + nt.beat, off = juce::jmin (on + nt.length, cEnd);
                        if (on >= cEnd) continue;
                        if (on >= b0 && on < b1)
                            t.midi.addEvent (juce::MidiMessage::noteOn (1, nt.pitch, juce::jlimit (0.01f, 1.0f, nt.velocity)), (int) ((on - b0) / bps));
                        if (off >= b0 && off < b1)
                            t.midi.addEvent (juce::MidiMessage::noteOff (1, nt.pitch), juce::jmin (n - 1, (int) ((off - b0) / bps)));
                    }
                }
            const bool liveHere = (int) ti == sel || t.armed.load();
            if (liveHere)
                for (const auto m : liveBlock)
                {
                    if (m.samplePosition < offset || m.samplePosition >= offset + n) continue;
                    const auto msg = m.getMessage();
                    t.midi.addEvent (msg, m.samplePosition - offset);
                    if (rec && t.armed.load() && (msg.isNoteOn() || msg.isNoteOff()))
                    {
                        const juce::SpinLock::ScopedTryLockType rl (recLock);
                        if (rl.isLocked() && recNotes.size() < recNotes.capacity())
                            recNotes.push_back ({ t.id, b0 + (m.samplePosition - offset) * bps, msg });
                    }
                }
            if (t.instrument != nullptr)
            {
                if (buf.getNumChannels() < t.instrument->getTotalNumOutputChannels()) continue;
                t.instrument->processBlock (buf, t.midi);
            }
        }
        else
        {
            if (run)
                for (auto& c : t.clips)
                {
                    if (! c->isAudio() || c->start >= b1 || c->start + c->length <= b0) continue;
                    const double spb = 1.0 / bps;   // samples per beat
                    const auto& a = *c->audio;
                    const juce::int64 first = (juce::int64) std::llround ((b0 - c->start) * spb);
                    const juce::int64 lenS = juce::jmin ((juce::int64) a.getNumSamples(), (juce::int64) (c->length * spb));
                    for (int ch = 0; ch < 2; ++ch)
                    {
                        auto* d = buf.getWritePointer (ch);
                        const auto* s = a.getReadPointer (juce::jmin (ch, a.getNumChannels() - 1));
                        for (int i = 0; i < n; ++i)
                        {
                            const auto k = first + i;
                            if (k >= 0 && k < lenS) d[i] += s[k];
                        }
                    }
                }
            if (t.armed.load())
            {
                const int c0 = t.inputPair * 2, c1 = c0 + 1;
                const float* i0 = c0 < numIn && in[c0] != nullptr ? in[c0] + offset : nullptr;
                const float* i1 = c1 < numIn && in[c1] != nullptr ? in[c1] + offset : i0;
                if (i0 != nullptr)
                {
                    buf.addFrom (0, 0, i0, n);
                    buf.addFrom (1, 0, i1, n);
                    if (rec && t.recorder != nullptr)
                    {
                        const float* chans[2] { i0, i1 };
                        t.recorder->write (chans, n);
                    }
                }
            }
        }

        if (t.insertOn.load() && t.insert != nullptr)
        {
            t.insert->setTempo (bpm.load());
            juce::AudioBuffer<float> st (buf.getArrayOfWritePointers(), 2, n);
            juce::MidiBuffer none;
            t.insert->processBlock (st, none);
        }

        const bool audible = ! t.mute.load() && (! anySolo || t.solo.load());
        const float vol = audible ? t.volume.load() : 0.0f, pan = t.pan.load();
        const float gl = vol * juce::jmin (1.0f, 1.0f - pan), gr = vol * juce::jmin (1.0f, 1.0f + pan);
        float pl = 0, pr = 0;
        if (vol > 0)
        {
            buf.applyGain (0, 0, n, gl);
            buf.applyGain (1, 0, n, gr);
            pl = buf.getMagnitude (0, 0, n); pr = buf.getMagnitude (1, 0, n);
            for (int c = 0; c < 2; ++c)
            {
                mixBuf.addFrom (c, offset, buf, c, 0, n);
                if (const float s = t.sendReverb.load(); s > 0) revBuf.addFrom (c, offset, buf, c, 0, n, s);
                if (const float s = t.sendDelay.load(); s > 0) dlyBuf.addFrom (c, offset, buf, c, 0, n, s);
            }
        }
        t.peakL = juce::jmax (pl, t.peakL.load() * 0.85f);
        t.peakR = juce::jmax (pr, t.peakR.load() * 0.85f);
    }

    // the metronome: a short click on each beat, higher on the bar
    if (run && metronome.load())
    {
        for (int i = 0; i < n; ++i)
        {
            const double b = b0 + i * bps;
            const double prev = b - bps;
            if (std::floor (b) != std::floor (prev) || (i == 0 && std::abs (b - std::round (b)) < bps * 0.5))
            {
                const auto beat = (long long) std::llround (b);
                clickFreq = beat % 4 == 0 ? 1600 : 1000;
                clickLeft = (int) (rate * 0.03);
                clickPhase = 0;
            }
            if (clickLeft > 0)
            {
                const float env = (float) clickLeft / (float) (rate * 0.03);
                const float v = 0.25f * env * env * (float) std::sin (clickPhase);
                clickPhase += 2 * juce::MathConstants<double>::pi * clickFreq / rate;
                mixBuf.addSample (0, offset + i, v);
                mixBuf.addSample (1, offset + i, v);
                --clickLeft;
            }
        }
    }
}

void Engine::timerCallback()
{
    // MIDI keyboards: open what is new
    for (auto& d : juce::MidiInput::getAvailableDevices())
    {
        if (openIds.contains (d.identifier) || d.name.containsIgnoreCase ("Midi Through")) continue;
        if (auto m = juce::MidiInput::openDevice (d.identifier, this))
        {
            m->start();
            openInputs.add (m.release());
            openIds.add (d.identifier);
            sendChangeMessage();
        }
    }
}

// ------------------------------------------------------------------------------------------------ project
void Engine::newProject()
{
    {
        const juce::ScopedLock sl (lock);
        tracks.clear();
    }
    projectName = "Song " + juce::Time::getCurrentTime().formatted ("%Y-%m-%d %H%M");
    projectFolder = projectsRoot().getChildFile (projectName);
    bpm = 120; loop = false; loopStart = 0; loopEnd = 16;
    setPosition (0);
    juce::String err;
    addTrack (TrackType::instrument, "ob37");
    addTrack (TrackType::instrument, "pb100");
    addTrack (TrackType::audio, {});
    selectedTrack = 0;
    sendChangeMessage();
}

bool Engine::importAudio (int index, const juce::File& f, double atBeat)
{
    auto data = readAudio (f, rate);
    if (data == nullptr) return false;
    auto dir = projectFolder.getChildFile ("audio");
    dir.createDirectory();
    auto copy = dir.getNonexistentChildFile (f.getFileNameWithoutExtension(), f.getFileExtension());
    f.copyFileTo (copy);
    auto c = std::make_shared<Clip>();
    c->start = atBeat;
    c->length = data->getNumSamples() / rate * bpm.load() / 60.0;
    c->audio = data;
    c->file = copy.getRelativePathFrom (projectFolder);
    c->name = f.getFileNameWithoutExtension();
    const juce::ScopedLock sl (lock);
    if (index < 0 || index >= (int) tracks.size()) return false;
    tracks[(size_t) index]->clips.push_back (c);
    sendChangeMessage();
    return true;
}

bool Engine::save (juce::String& error)
{
    if (! projectFolder.createDirectory()) { error = "Could not create " + projectFolder.getFullPathName(); return false; }
    juce::DynamicObject::Ptr root = new juce::DynamicObject();
    root->setProperty ("format", "ours-blanc-studio/1");
    root->setProperty ("name", projectName);
    root->setProperty ("bpm", bpm.load());
    root->setProperty ("metronome", metronome.load());
    root->setProperty ("loop", loop.load());
    root->setProperty ("loopStart", loopStart.load());
    root->setProperty ("loopEnd", loopEnd.load());
    root->setProperty ("masterVolume", masterVolume.load());
    juce::Array<juce::var> ts;
    const juce::ScopedLock sl (lock);
    for (auto& t : tracks)
    {
        juce::DynamicObject::Ptr o = new juce::DynamicObject();
        o->setProperty ("name", t->name);
        o->setProperty ("type", t->type == TrackType::audio ? "audio" : "instrument");
        o->setProperty ("colour", t->colour.toString());
        o->setProperty ("instrument", t->instrumentId);
        if (t->instrument != nullptr)
        {
            juce::MemoryBlock mb; t->instrument->getStateInformation (mb);
            o->setProperty ("state", mb.toBase64Encoding());
        }
        { juce::MemoryBlock mb; t->insert->getStateInformation (mb); o->setProperty ("insert", mb.toBase64Encoding()); }
        o->setProperty ("insertOn", t->insertOn.load());
        o->setProperty ("volume", t->volume.load());
        o->setProperty ("pan", t->pan.load());
        o->setProperty ("sendReverb", t->sendReverb.load());
        o->setProperty ("sendDelay", t->sendDelay.load());
        o->setProperty ("mute", t->mute.load());
        o->setProperty ("solo", t->solo.load());
        o->setProperty ("inputPair", t->inputPair);
        juce::Array<juce::var> cs;
        for (auto& c : t->clips)
        {
            juce::DynamicObject::Ptr co = new juce::DynamicObject();
            co->setProperty ("start", c->start);
            co->setProperty ("length", c->length);
            co->setProperty ("name", c->name);
            if (c->isAudio()) co->setProperty ("file", c->file);
            juce::Array<juce::var> ns;
            for (auto& nt : c->notes) ns.add (juce::Array<juce::var> { nt.beat, nt.length, nt.pitch, nt.velocity });
            co->setProperty ("notes", ns);
            cs.add (juce::var (co.get()));
        }
        o->setProperty ("clips", cs);
        ts.add (juce::var (o.get()));
    }
    root->setProperty ("tracks", ts);
    { juce::MemoryBlock mb; reverbReturn.getStateInformation (mb); root->setProperty ("reverb", mb.toBase64Encoding()); }
    { juce::MemoryBlock mb; delayReturn.getStateInformation (mb); root->setProperty ("delay", mb.toBase64Encoding()); }
    auto f = projectFolder.getChildFile ("project.json");
    if (! f.replaceWithText (juce::JSON::toString (juce::var (root.get())))) { error = "Could not write " + f.getFullPathName(); return false; }
    return true;
}

bool Engine::load (const juce::File& folder, juce::String& error)
{
    const auto v = juce::JSON::parse (folder.getChildFile ("project.json"));
    if (! v.isObject()) { error = "Not an ours-blanc Studio project: " + folder.getFileName(); return false; }
    stop();
    std::vector<std::unique_ptr<Track>> loaded;
    {   // OURS-BLANC 37 has one engine: let the old project's go before the new one takes it
        const juce::ScopedLock sl (lock);
        tracks.clear();
    }
    projectFolder = folder;
    projectName = v["name"].toString().isNotEmpty() ? v["name"].toString() : folder.getFileName();
    bpm = (double) v.getProperty ("bpm", 120.0);
    metronome = (bool) v.getProperty ("metronome", true);
    loop = (bool) v.getProperty ("loop", false);
    loopStart = (double) v.getProperty ("loopStart", 0.0);
    loopEnd = (double) v.getProperty ("loopEnd", 16.0);
    masterVolume = (float) (double) v.getProperty ("masterVolume", 0.9);
    auto b64 = [] (const juce::var& s) { juce::MemoryBlock mb; mb.fromBase64Encoding (s.toString()); return mb; };
    if (v.hasProperty ("reverb")) { auto mb = b64 (v["reverb"]); reverbReturn.setStateInformation (mb.getData(), (int) mb.getSize()); }
    if (v.hasProperty ("delay")) { auto mb = b64 (v["delay"]); delayReturn.setStateInformation (mb.getData(), (int) mb.getSize()); }
    if (auto* arr = v["tracks"].getArray())
        for (auto& o : *arr)
        {
            auto t = std::make_unique<Track>();
            t->id = nextId++;
            t->name = o["name"].toString();
            t->type = o["type"].toString() == "audio" ? TrackType::audio : TrackType::instrument;
            t->colour = juce::Colour::fromString (o["colour"].toString());
            t->instrumentId = o["instrument"].toString();
            if (t->type == TrackType::instrument)
            {
                juce::String err;
                t->instrument = createInstrument (t->instrumentId, err);
                if (t->instrument == nullptr) { error << err << "\n"; t->instrument = std::make_unique<Pb100Processor>(); t->instrumentId = "pb100"; }
                else if (o.hasProperty ("state")) { auto mb = b64 (o["state"]); t->instrument->setStateInformation (mb.getData(), (int) mb.getSize()); }
            }
            prepareTrack (*t);
            if (o.hasProperty ("insert")) { auto mb = b64 (o["insert"]); t->insert->setStateInformation (mb.getData(), (int) mb.getSize()); }
            t->insertOn = (bool) o.getProperty ("insertOn", false);
            t->volume = (float) (double) o.getProperty ("volume", 0.8);
            t->pan = (float) (double) o.getProperty ("pan", 0.0);
            t->sendReverb = (float) (double) o.getProperty ("sendReverb", 0.0);
            t->sendDelay = (float) (double) o.getProperty ("sendDelay", 0.0);
            t->mute = (bool) o.getProperty ("mute", false);
            t->solo = (bool) o.getProperty ("solo", false);
            t->inputPair = (int) o.getProperty ("inputPair", 0);
            if (auto* cs = o["clips"].getArray())
                for (auto& co : *cs)
                {
                    auto c = std::make_shared<Clip>();
                    c->start = co["start"]; c->length = co["length"]; c->name = co["name"].toString();
                    if (co.hasProperty ("file"))
                    {
                        c->file = co["file"].toString();
                        c->audio = readAudio (folder.getChildFile (c->file), rate);
                        if (c->audio == nullptr) { error << "Missing audio: " << c->file << "\n"; continue; }
                    }
                    if (auto* ns = co["notes"].getArray())
                        for (auto& nv : *ns)
                            c->notes.push_back ({ (double) nv[0], (double) nv[1], (int) nv[2], (float) (double) nv[3] });
                    t->clips.push_back (c);
                }
            loaded.push_back (std::move (t));
        }
    {
        const juce::ScopedLock sl (lock);
        tracks = std::move (loaded);
        selectedTrack = tracks.empty() ? -1 : 0;
    }
    setPosition (0);
    sendChangeMessage();
    return true;
}
} // namespace obs
