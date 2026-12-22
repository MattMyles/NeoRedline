#pragma once
// Updates from inside REDLINE SYNTH's standalone app: asks GitHub for the latest release, and if it is newer downloads the Mac
// installer next to the other downloads, checks it (the checksum GitHub publishes, and that Apple's signature on it is ours),
// and hands it to the macOS Installer. Nothing is installed without the Installer's own password prompt.
#include <juce_core/juce_core.h>
#include "UpdateCheck.h"

namespace c8
{
struct UpdateInfo
{
    juce::String version, pageUrl, assetName, assetUrl, sha256;
    juce::int64 size = 0;
};

class Updater : private juce::Thread
{
public:
    enum State { Idle = 0, Checking, UpToDate, Available, Failed, Downloading, Ready };

    // `currentVersion` is the running app's version. Tests point `repo` and `downloadFolder` elsewhere.
    Updater (juce::String currentVersion, juce::String repo = "MattMyles/NeoRedline",
             juce::String assetName = "REDLINE-SYNTH-macOS-Standalone.pkg",
             juce::File downloadFolder = juce::File::getSpecialLocation (juce::File::userHomeDirectory).getChildFile ("Downloads"))
        : juce::Thread ("update check"), current (std::move (currentVersion)), repoName (std::move (repo)),
          wantedAsset (std::move (assetName)), folder (std::move (downloadFolder)) {}
    ~Updater() override { stopThread (30000); }

    State state() const { return (State) st.load(); }
    float progress() const { return prog.load(); }
    juce::String message() const { const juce::ScopedLock sl (lock); return msg; }
    UpdateInfo info() const { const juce::ScopedLock sl (lock); return found; }
    juce::File downloaded() const { const juce::ScopedLock sl (lock); return file; }
    const juce::String& currentVersion() const { return current; }
    bool versionIsKnown() const { std::array<int, 3> v; return parseVersion (current.toStdString(), v); }

    // both run in the background; poll state()
    void check()
    {
        if (isThreadRunning() || ! versionIsKnown()) return;
        job = 1; st = Checking; startThread();
    }
    void download()
    {
        if (isThreadRunning() || state() != Available || found.assetUrl.isEmpty()) return;
        job = 2; prog = 0.f; st = Downloading; startThread();
    }
    static void openInstaller (const juce::File& pkg) { pkg.startAsProcess(); }

private:
    void run() override { if (job == 1) doCheck(); else doDownload(); }

    void fail (const juce::String& m) { { const juce::ScopedLock sl (lock); msg = m; } st = Failed; }

    std::unique_ptr<juce::InputStream> open (const juce::String& url, int timeoutMs) const
    {
        return juce::URL (url).createInputStream (juce::URL::InputStreamOptions (juce::URL::ParameterHandling::inAddress)
                                                      .withConnectionTimeoutMs (timeoutMs)
                                                      .withNumRedirectsToFollow (6)
                                                      .withExtraHeaders ("User-Agent: REDLINE-SYNTH-updater\r\nAccept: application/vnd.github+json\r\n"));
    }

    void doCheck()
    {
        auto in = open ("https://api.github.com/repos/" + repoName + "/releases/latest", 10000);
        if (in == nullptr) { fail ("COULD NOT REACH GITHUB  //  CHECK THE INTERNET CONNECTION"); return; }
        const auto v = juce::JSON::parse (in->readEntireStreamAsString());
        const auto tag = v["tag_name"].toString();
        if (! v.isObject() || tag.isEmpty()) { fail ("GITHUB'S ANSWER COULD NOT BE READ  //  TRY AGAIN LATER"); return; }
        if (! isNewerVersion (tag.toStdString(), current.toStdString())) { st = UpToDate; return; }

        UpdateInfo i;
        i.version = tag.trimCharactersAtStart ("vV");
        i.pageUrl = v["html_url"].toString();
        if (auto* assets = v["assets"].getArray())
            for (const auto& a : *assets)
                if (a["name"].toString() == wantedAsset)
                {
                    i.assetName = wantedAsset;
                    i.assetUrl = a["browser_download_url"].toString();
                    i.size = (juce::int64) a["size"];
                    const auto d = a["digest"].toString();
                    if (d.startsWith ("sha256:")) i.sha256 = d.fromFirstOccurrenceOf (":", false, false).toLowerCase();
                }
        { const juce::ScopedLock sl (lock); found = i; }
        st = Available;
    }

    void doDownload()
    {
        const auto i = info();
        auto in = open (i.assetUrl, 15000);
        if (in == nullptr) { fail ("COULD NOT START THE DOWNLOAD"); return; }
        folder.createDirectory();
        const auto dest = folder.getChildFile (i.assetName);
        juce::TemporaryFile tmp (dest);
        {
            juce::FileOutputStream out (tmp.getFile());
            if (! out.openedOk()) { fail ("COULD NOT WRITE TO THE DOWNLOADS FOLDER"); return; }
            out.setPosition (0); out.truncate();
            std::vector<char> buf (64 * 1024);
            juce::int64 got = 0;
            while (! threadShouldExit())
            {
                const int n = in->read (buf.data(), (int) buf.size());
                if (n <= 0) break;
                out.write (buf.data(), (size_t) n);
                got += n;
                if (i.size > 0) prog = (float) ((double) got / (double) i.size);
            }
            out.flush();
            if (threadShouldExit()) { tmp.deleteTemporaryFile(); fail ("UPDATE CANCELLED"); return; }
            if (got <= 0 || (i.size > 0 && got != i.size)) { tmp.deleteTemporaryFile(); fail ("THE DOWNLOAD WAS INCOMPLETE  //  TRY AGAIN"); return; }
        }
       #if JUCE_MAC
        if (i.sha256.isNotEmpty() && sha256Of (tmp.getFile()) != i.sha256) { tmp.deleteTemporaryFile(); fail ("THE DOWNLOAD DID NOT MATCH ITS CHECKSUM  //  NOT INSTALLED"); return; }
        if (! tmp.overwriteTargetFileWithTemporary()) { fail ("COULD NOT SAVE THE INSTALLER TO THE DOWNLOADS FOLDER"); return; }
        if (! signedByUs (dest)) { dest.deleteFile(); fail ("THE INSTALLER IS NOT SIGNED BY FISHER DYNAMICS  //  NOT INSTALLED"); return; }
       #else
        if (! tmp.overwriteTargetFileWithTemporary()) { fail ("COULD NOT SAVE THE INSTALLER"); return; }
       #endif
        { const juce::ScopedLock sl (lock); file = dest; }
        prog = 1.f;
        st = Ready;
    }

   #if JUCE_MAC
    static juce::String runCommand (const juce::StringArray& args)
    {
        juce::ChildProcess p;
        if (! p.start (args)) return {};
        const auto out = p.readAllProcessOutput();
        p.waitForProcessToFinish (20000);
        return out;
    }
    static juce::String sha256Of (const juce::File& f) { return runCommand ({ "/usr/bin/shasum", "-a", "256", f.getFullPathName() }).upToFirstOccurrenceOf (" ", false, false).trim().toLowerCase(); }
    // Apple's Developer ID team that signs our installers
    static bool signedByUs (const juce::File& pkg)
    {
        const auto out = runCommand ({ "/usr/sbin/pkgutil", "--check-signature", pkg.getFullPathName() });
        return out.contains ("signed by a developer certificate issued by Apple") && out.contains ("69XC9VDMF2");
    }
   #endif

    const juce::String current, repoName, wantedAsset;
    const juce::File folder;
    std::atomic<int> st { Idle }, job { 0 };
    std::atomic<float> prog { 0.f };
    mutable juce::CriticalSection lock;
    juce::String msg;
    UpdateInfo found;
    juce::File file;
};
} // namespace c8
