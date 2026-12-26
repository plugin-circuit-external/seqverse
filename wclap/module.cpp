/*
    SeqVerse as module.wasm: the original's processor, wrapped by the kit's plugin.cpp. SEQVERSE_HEADLESS leaves out the editor, which is
    ui.wasm (editor.cpp). sync.h lists what the two exchange.
*/

#include "sync.h"

#include <wclap_juce/plugin.h>

#include <clap/plugin-features.h>

namespace
{
using namespace seqverse_sync;

/** Runs on the main thread, while the audio thread may be processing. */
struct Page final : wclap_juce::PageExtension
{
    void opened() override { needsTake = ! lastTake.empty(); }

    void update (juce::AudioProcessor& processor, const Sender& send) override
    {
        const auto status = SeqVerseSync::getStatus (static_cast<SeqVerseProcessor&> (processor));
        send (kStatus, &status, sizeof (status));

        if (std::exchange (needsTake, false))
            send (kTake, lastTake.data(), lastTake.size());
    }

    bool needsMainThread (juce::AudioProcessor& processor) const noexcept override
    {
        return SeqVerseSync::hasWork (static_cast<SeqVerseProcessor&> (processor));
    }

    void runMainThread (juce::AudioProcessor& processor) override
    {
        if (auto take = SeqVerseSync::takeCareOfTakes (static_cast<SeqVerseProcessor&> (processor)); ! take.empty())
        {
            lastTake = std::move (take);
            needsTake = true;
        }
    }

private:
    Bytes lastTake; // its frame
    bool needsTake = false;
};
} // namespace

std::unique_ptr<wclap_juce::PageExtension> wclap_juce::createPageExtension() { return std::make_unique<Page>(); }

const wclap_juce::PluginInfo& wclap_juce::getPluginInfo()
{
    static const char* const features[] = { CLAP_PLUGIN_FEATURE_NOTE_EFFECT, "utility", nullptr }; // the original's

    static const PluginInfo info {
        "com.henrik.seqverse", // the original's
        "SeqVerse",
        "Henrik",
        "https://github.com/travisdk/seqverse",
        JucePlugin_VersionString,
        "Generative MIDI sequencer",
        features,
        "/ui/index.html",
        950,
        500
    };

    return info;
}
