/*
    What the engine (module.wasm) tells the editor (ui.wasm) besides the parameters, which the kit's bridge carries. Both sides hold a
    complete SeqVerseProcessor. The editor's never plays.

        status    module -> UI   Status, about 30 times a second
        take      module -> UI   TakeHeader and the events of the last take, when it is finished and when a page opens. The page writes the
                                 MIDI file with the original's code, into its own memory, and offers it as a download
*/

#pragma once

#include "PluginProcessor.h"

#include <wclap_juce/protocol.h>

#include <cstring>
#include <span>
#include <vector>

namespace seqverse_sync
{
enum Frame : uint8_t
{
    kStatus = juce::webclap::protocol::firstPluginType,
    kTake
};

using Bytes = std::vector<uint8_t>;

struct Status
{
    int32_t playing, recording;
};

struct TakeHeader
{
    double startQuarters, bpm, endBeats;
    take::Description description;
    int32_t numerator, denominator, noteOns, numEvents;
};

static_assert (std::is_trivially_copyable_v<TakeHeader> && std::is_trivially_copyable_v<take::Event>);
} // namespace seqverse_sync

/** The processor's private members, which has this struct as a friend. */
struct SeqVerseSync
{
    using TakeHeader = seqverse_sync::TakeHeader;

    static bool hasWork (const SeqVerseProcessor& p) { return p.unarmRecord || p.takeState == take::finished; }

    /** What the original's TakeWriter does on its own thread. Returns the frame of a take that has been finished, or nothing. */
    static seqverse_sync::Bytes takeCareOfTakes (SeqVerseProcessor& p)
    {
        if (p.unarmRecord.exchange (false))
            p.recordParam->setValueNotifyingHost (0.0f);

        if (p.takeState.load (std::memory_order_acquire) != take::finished)
            return {};

        const auto& t = p.current;
        const TakeHeader header { t.startQuarters, t.bpm, t.endBeats, t.description, t.tsigNumerator, t.tsigDenominator, t.noteOns, t.count };
        const auto size = (size_t) t.count * sizeof (take::Event);
        seqverse_sync::Bytes bytes (sizeof (header) + size);
        std::memcpy (bytes.data(), &header, sizeof (header));
        std::memcpy (bytes.data() + sizeof (header), t.events.data(), size);
        p.takeState.store (take::idle, std::memory_order_release);
        return bytes;
    }

    /** In the page: the take's file. */
    static void writeTake (SeqVerseProcessor& p, std::span<const uint8_t> bytes)
    {
        TakeHeader header;
        if (bytes.size() < sizeof (header))
            return;
        std::memcpy (&header, bytes.data(), sizeof (header));
        bytes = bytes.subspan (sizeof (header));
        if (header.numEvents < 0 || header.numEvents > take::kCapacity || bytes.size() != (size_t) header.numEvents * sizeof (take::Event))
            return;

        auto& t = p.current;
        t.begin (header.startQuarters, header.bpm, header.numerator, header.denominator, 0.0);
        std::memcpy (t.events.data(), bytes.data(), bytes.size());
        t.count = header.numEvents;
        t.noteOns = header.noteOns;
        t.endBeats = header.endBeats;
        t.description = header.description;
        p.writeTake();
    }

    static seqverse_sync::Status getStatus (const SeqVerseProcessor& p) { return { p.isHostPlaying(), p.isRecording() }; }

    static void setStatus (SeqVerseProcessor& p, const seqverse_sync::Status& s)
    {
        p.hostPlaying = s.playing != 0;
        p.takeState = s.recording != 0 ? take::recording : take::idle;
    }
};
