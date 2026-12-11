#include "Params.h"

namespace Params
{
using namespace juce;
using APF = AudioParameterFloat;
using APB = AudioParameterBool;
using APC = AudioParameterChoice;

static NormalisableRange<float> freqRange (float lo, float hi)
{
    NormalisableRange<float> r (lo, hi);
    r.setSkewForCentre (std::sqrt (lo * hi));
    return r;
}

static AudioParameterFloatAttributes withSuffix (const String& s, int decimals = 0)
{
    return AudioParameterFloatAttributes()
        .withLabel (s)
        .withStringFromValueFunction ([s, decimals] (float v, int) { return String (v, decimals) + " " + s; });
}

static AudioParameterFloatAttributes hzAttr()
{
    return AudioParameterFloatAttributes().withLabel ("Hz").withStringFromValueFunction ([] (float v, int)
    {
        return v >= 1000.0f ? String (v / 1000.0f, 1) + " kHz" : String (roundToInt (v)) + " Hz";
    });
}

AudioProcessorValueTreeState::ParameterLayout createLayout()
{
    AudioProcessorValueTreeState::ParameterLayout l;
    auto pct = [] { return withSuffix ("%"); };
    auto f = [&l] (const char* id, const char* name, NormalisableRange<float> r, float def, AudioParameterFloatAttributes a)
    {
        l.add (std::make_unique<APF> (ParameterID { id, 1 }, name, r, def, a));
    };
    auto b = [&l] (const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<APB> (ParameterID { id, 1 }, name, def));
    };

    const ParamValues d;

    // Global
    f (PID::inGain,  "Input",  { -24.0f, 24.0f, 0.1f }, 0.0f, withSuffix ("dB", 1));
    f (PID::outGain, "Output", { -24.0f, 24.0f, 0.1f }, 0.0f, withSuffix ("dB", 1));
    b (PID::printWetOnly, "Print Wet Only", d.printWetOnly);

    // 1. Reverse Reverb
    b (PID::rrOn, "RevVerb On", false);
    f (PID::rrDecay,    "RevVerb Decay",    { 0.3f, rrDecayMax, 0.01f, 0.6f }, d.rrDecay, withSuffix ("s", 2));
    f (PID::rrPreDelay, "RevVerb PreDelay", { 0.0f, rrPreDelayMaxMs, 1.0f }, d.rrPreDelayMs, withSuffix ("ms"));
    f (PID::rrLowCut,   "RevVerb Low Cut",  freqRange (20.0f, 2000.0f), d.rrLowCut, hzAttr());
    f (PID::rrHighCut,  "RevVerb High Cut", freqRange (1000.0f, 20000.0f), d.rrHighCut, hzAttr());

    // 2. Reverse Delay
    b (PID::dlOn, "RevDelay On", false);
    l.add (std::make_unique<APC> (ParameterID { PID::dlRate, 1 }, "RevDelay Rate", delayRateNames(), d.dlRate));
    f (PID::dlFeedback, "RevDelay Feedback", { 0.0f, 90.0f, 0.1f }, d.dlFeedback, pct());
    f (PID::dlLowCut,   "RevDelay Low Cut",  freqRange (20.0f, 2000.0f), d.dlLowCut, hzAttr());
    f (PID::dlHighCut,  "RevDelay High Cut", freqRange (1000.0f, 20000.0f), d.dlHighCut, hzAttr());
    b (PID::dlPingPong, "RevDelay PingPong", d.dlPingPong);

    // 3. Lo-Fi
    b (PID::lfOn,   "LoFi On", false);
    b (PID::tapeOn, "Tape On", d.tapeOn);
    f (PID::tapeDrive, "Tape Drive", { 0.0f, 100.0f, 0.1f }, d.tapeDrive, pct());
    b (PID::wobOn,  "Wobble On", d.wobOn);
    f (PID::wobDepth, "Wobble Depth", { 0.0f, 100.0f, 0.1f }, d.wobDepth, pct());
    f (PID::wobRate,  "Wobble Rate",  { 0.1f, 8.0f, 0.01f, 0.5f }, d.wobRate, withSuffix ("Hz", 2));
    b (PID::distOn, "Distortion On", d.distOn);
    f (PID::distDrive, "Distortion Drive", { 0.0f, 100.0f, 0.1f }, d.distDrive, pct());
    f (PID::distTone,  "Distortion Tone",  { 0.0f, 100.0f, 0.1f }, d.distTone, pct());
    b (PID::choOn,  "Chorus On", d.choOn);
    f (PID::choRate,  "Chorus Rate",  { 0.05f, 5.0f, 0.01f, 0.5f }, d.choRate, withSuffix ("Hz", 2));
    f (PID::choDepth, "Chorus Depth", { 0.0f, 100.0f, 0.1f }, d.choDepth, pct());
    f (PID::lfMix,    "LoFi Mix",     { 0.0f, 100.0f, 0.1f }, d.lfMix, pct());

    // 4. Granular Atmos
    b (PID::grOn, "Granular On", false);
    f (PID::grSize,    "Grain Size",    { 20.0f, 500.0f, 1.0f, 0.6f }, d.grSize, withSuffix ("ms"));
    f (PID::grDensity, "Grain Density", { 1.0f, 50.0f, 0.1f, 0.6f }, d.grDensity, withSuffix ("/s", 1));
    f (PID::grSpray,   "Grain Spray",   { 0.0f, 1000.0f, 1.0f, 0.6f }, d.grSpray, withSuffix ("ms"));
    f (PID::grPitch,   "Grain Pitch",   { -12.0f, 12.0f, 1.0f }, d.grPitch, withSuffix ("st"));
    f (PID::grReverse, "Grain Reverse", { 0.0f, 100.0f, 0.1f }, d.grReverse, pct());
    f (PID::grSpace,   "Grain Space",   { 0.0f, 100.0f, 0.1f }, d.grSpace, pct());
    b (PID::grFreeze,  "Grain Freeze", false);
    f (PID::grMix,     "Granular Mix",  { 0.0f, 100.0f, 0.1f }, d.grMix, pct());

    // 5. Bajo el mar
    b (PID::uwOn, "Underwater On", false);
    f (PID::uwSink,  "Underwater Sink",  { 0.0f, 100.0f, 0.1f }, d.uwSink, pct());
    f (PID::uwWaves, "Underwater Waves", { 0.0f, 100.0f, 0.1f }, d.uwWaves, pct());
    f (PID::uwMix,   "Underwater Mix",   { 0.0f, 100.0f, 0.1f }, d.uwMix, pct());

    return l;
}

// El orden de esta lista debe coincidir con snapshot().
static const char* const readerOrder[] = {
    PID::inGain, PID::outGain, PID::printWetOnly,
    PID::rrOn, PID::rrDecay, PID::rrPreDelay, PID::rrLowCut, PID::rrHighCut,
    PID::dlOn, PID::dlRate, PID::dlFeedback, PID::dlLowCut, PID::dlHighCut, PID::dlPingPong,
    PID::lfOn, PID::tapeOn, PID::tapeDrive, PID::wobOn, PID::wobDepth, PID::wobRate,
    PID::distOn, PID::distDrive, PID::distTone, PID::choOn, PID::choRate, PID::choDepth, PID::lfMix,
    PID::grOn, PID::grSize, PID::grDensity, PID::grSpray, PID::grPitch, PID::grReverse, PID::grSpace,
    PID::grFreeze, PID::grMix,
    PID::uwOn, PID::uwSink, PID::uwWaves, PID::uwMix
};

Reader::Reader (AudioProcessorValueTreeState& s)
{
    for (auto* id : readerOrder)
    {
        auto* p = s.getRawParameterValue (id);
        jassert (p != nullptr);
        ptrs.push_back (p);
    }
}

ParamValues Reader::snapshot() const noexcept
{
    ParamValues v;
    size_t i = 0;
    auto fl = [&] { return ptrs[i++]->load (std::memory_order_relaxed); };
    auto bo = [&] { return fl() > 0.5f; };

    v.inGainDb = fl(); v.outGainDb = fl(); v.printWetOnly = bo();
    v.rrOn = bo(); v.rrDecay = fl(); v.rrPreDelayMs = fl(); v.rrLowCut = fl(); v.rrHighCut = fl();
    v.dlOn = bo(); v.dlRate = roundToInt (fl()); v.dlFeedback = fl(); v.dlLowCut = fl(); v.dlHighCut = fl();
    v.dlPingPong = bo();
    v.lfOn = bo(); v.tapeOn = bo(); v.tapeDrive = fl(); v.wobOn = bo(); v.wobDepth = fl(); v.wobRate = fl();
    v.distOn = bo(); v.distDrive = fl(); v.distTone = fl(); v.choOn = bo(); v.choRate = fl(); v.choDepth = fl();
    v.lfMix = fl();
    v.grOn = bo(); v.grSize = fl(); v.grDensity = fl(); v.grSpray = fl(); v.grPitch = fl(); v.grReverse = fl();
    v.grSpace = fl(); v.grFreeze = bo(); v.grMix = fl();
    v.uwOn = bo(); v.uwSink = fl(); v.uwWaves = fl(); v.uwMix = fl();
    jassert (i == ptrs.size());
    return v;
}
}
