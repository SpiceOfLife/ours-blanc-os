// SPDX-License-Identifier: GPL-3.0-only
#include "PresetLibrary.h"

#if ! JUCE_MAC && ! JUCE_IOS
namespace ob
{
juce::File iCloudContainerDocuments() { return {}; }
juce::File appGroupFolder() { return {}; }
void iCloudFetch (const juce::File&) {}
}
#endif

PresetLibrary& PresetLibrary::get()
{
    static PresetLibrary lib;
    return lib;
}

PresetLibrary::PresetLibrary()
{
    juce::PropertiesFile::Options o;
    o.applicationName = "OURS-BLANC 37";
    o.filenameSuffix = ".settings";
    o.osxLibrarySubFolder = "Application Support";
    o.folderName = "OURS-BLANC 37";
    props = std::make_unique<juce::PropertiesFile> (o);
    resolve();
}

void PresetLibrary::resolve()
{
    isICloud = false;
    const auto chosen = props->getValue ("presetFolder");
    if (chosen.isNotEmpty() && juce::File::isAbsolutePath (chosen) && juce::File (chosen).isDirectory())
    {
        resolved = juce::File (chosen);
        where = resolved.getFullPathName().contains ("Mobile Documents") ? "iCloud Drive" : resolved.getFileName();
        isICloud = resolved.getFullPathName().contains ("Mobile Documents");
        return;
    }
    if (auto c = ob::iCloudContainerDocuments(); c != juce::File())
    {
        resolved = c; isICloud = true; where = "iCloud Drive";
        return;
    }
#if JUCE_MAC
    {   // the container made by the iOS app, seen in this Mac's iCloud Drive, or iCloud Drive itself
        auto home = juce::File::getSpecialLocation (juce::File::userHomeDirectory);
        auto box = home.getChildFile ("Library/Mobile Documents/iCloud~com~oursblanc~ob37/Documents");
        if (box.getParentDirectory().isDirectory()) { resolved = box; isICloud = true; where = "iCloud Drive"; return; }
        auto drive = home.getChildFile ("Library/Mobile Documents/com~apple~CloudDocs");
        if (drive.isDirectory()) { resolved = drive.getChildFile ("OURS-BLANC 37"); isICloud = true; where = "iCloud Drive"; return; }
        resolved = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("OURS-BLANC 37");
        where = "This Mac";
        return;
    }
#elif JUCE_IOS
    if (auto g = ob::appGroupFolder(); g != juce::File())
        resolved = g.getChildFile ("Presets");
    else
        resolved = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("Presets");
    where = "This device";
#else
    resolved = juce::File::getSpecialLocation (juce::File::userDocumentsDirectory).getChildFile ("OURS-BLANC 37");
    where = "This computer";
#endif
}

juce::File PresetLibrary::folder()
{
    if (! resolved.isDirectory()) resolved.createDirectory();
    return resolved;
}

juce::String PresetLibrary::whereText() { return where; }

void PresetLibrary::chooseFolder (const juce::File& f)
{
    props->setValue ("presetFolder", f == juce::File() ? juce::String() : f.getFullPathName());
    props->saveIfNeeded();
    resolve();
}

juce::Array<juce::File> PresetLibrary::list()
{
    auto files = folder().findChildFiles (juce::File::findFiles, false, "*.obpreset");
    std::sort (files.begin(), files.end(), [] (const juce::File& a, const juce::File& b)
               { return a.getFileNameWithoutExtension().compareNatural (b.getFileNameWithoutExtension()) < 0; });
    if (isICloud) ob::iCloudFetch (folder());   // (files on another device: they come in a moment)
    return files;
}

juce::String PresetLibrary::safeName (const juce::String& s)
{
    auto t = s.trim().retainCharacters ("ABCDEFGHIJKLMNOPQRSTUVWXYZabcdefghijklmnopqrstuvwxyz0123456789 -_.+#()");
    return t.isEmpty() ? juce::String ("PRESET") : t.substring (0, 24);
}

juce::File PresetLibrary::save (const juce::String& name, const void* bytes, size_t n)
{
    auto base = safeName (name);
    auto f = folder().getChildFile (base + ".obpreset");
    for (int i = 2; f.exists() && i < 1000; ++i)
        f = folder().getChildFile (base + " " + juce::String (i) + ".obpreset");
    f.replaceWithData (bytes, n);
    return f;
}
