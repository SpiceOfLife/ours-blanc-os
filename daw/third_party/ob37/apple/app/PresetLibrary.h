// SPDX-License-Identifier: GPL-3.0-only
// The .obpreset files: one folder the iOS app, the Mac app and the plug-ins share. In order:
//   the folder the person chose (Mac); the app's iCloud container (iCloud Drive > OURS-BLANC 37, synced between the
//   iPhone / iPad and the Mac); on a Mac without it, iCloud Drive's own OURS-BLANC 37 folder; else this device only
//   (iOS: the app group, so the app and its AUv3 see the same files; Mac: Documents/OURS-BLANC 37).
#pragma once
#include <juce_core/juce_core.h>
#include <juce_data_structures/juce_data_structures.h>

namespace ob
{
juce::File iCloudContainerDocuments();   // AppleFolders.mm: the ubiquity container's Documents, or {} (not signed / signed out)
juce::File appGroupFolder();             // AppleFolders.mm: the app group's container, or {}
void iCloudFetch (const juce::File& folder);   // ask iCloud for the files not on this device yet
}

class PresetLibrary
{
public:
    static PresetLibrary& get();
    juce::File folder();                             // where the files are (made if missing)
    juce::String whereText();                        // "iCloud Drive", "This Mac", ...
    bool synced() const { return isICloud; }
    void chooseFolder (const juce::File& f);         // (Mac) the person's own folder; {}: back to the default
    juce::Array<juce::File> list();                  // the .obpreset files, by name
    juce::File save (const juce::String& name, const void* bytes, size_t n);   // name.obpreset (a new name if taken)
    static juce::String safeName (const juce::String& s);

private:
    PresetLibrary();
    std::unique_ptr<juce::PropertiesFile> props;
    juce::File resolved;
    bool isICloud = false;
    juce::String where;
    void resolve();
};
