#include "PluginProcessor.h"
#include "PluginEditor.h"

using Coeffs = juce::dsp::IIR::Coefficients<float>;

//==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout MixMasterAudioProcessor::createLayout()
{
    using namespace juce;
    AudioProcessorValueTreeState::ParameterLayout l;

    auto addF = [&] (const char* id, const char* name, float mn, float mx, float def,
                     const char* unit = "", float centre = 0.0f)
    {
        NormalisableRange<float> r (mn, mx, 0.01f);
        if (centre > 0.0f)
            r.setSkewForCentre (centre);
        l.add (std::make_unique<AudioParameterFloat> (ParameterID { id, 1 }, name, r, def,
                                                      AudioParameterFloatAttributes().withLabel (unit)));
    };
    auto addB = [&] (const char* id, const char* name, bool def)
    {
        l.add (std::make_unique<AudioParameterBool> (ParameterID { id, 1 }, name, def));
    };

    // Entree + passe-haut
    addF ("inGain",   "Gain entree",        -24.0f, 24.0f, 0.0f, "dB");
    addB ("hpfOn",    "Passe-haut",         true);
    addF ("hpfFreq",  "Passe-haut freq",     20.0f, 400.0f, 80.0f, "Hz", 100.0f);

    // De-esser
    addB ("deessOn",     "De-esser",          true);
    addF ("deessFreq",   "De-esser freq",     3000.0f, 12000.0f, 6500.0f, "Hz", 6000.0f);
    addF ("deessThresh", "De-esser seuil",    -60.0f, 0.0f, -30.0f, "dB");
    addF ("deessRatio",  "De-esser ratio",    1.0f, 10.0f, 4.0f, ":1");

    // Egaliseur
    addB ("eqOn",     "Egaliseur",       true);
    addF ("bassGain", "Basses gain",     -15.0f, 15.0f, 0.0f, "dB");
    addF ("bassFreq", "Basses freq",     40.0f, 300.0f, 100.0f, "Hz", 120.0f);
    addF ("lmGain",   "Bas-med gain",    -15.0f, 15.0f, 0.0f, "dB");
    addF ("lmFreq",   "Bas-med freq",    150.0f, 1000.0f, 350.0f, "Hz", 400.0f);
    addF ("lmQ",      "Bas-med Q",       0.3f, 5.0f, 1.0f);
    addF ("hmGain",   "Haut-med gain",   -15.0f, 15.0f, 0.0f, "dB");
    addF ("hmFreq",   "Haut-med freq",   1000.0f, 8000.0f, 3000.0f, "Hz", 3000.0f);
    addF ("hmQ",      "Haut-med Q",      0.3f, 5.0f, 1.0f);
    addF ("airGain",  "Aigus gain",      -15.0f, 15.0f, 0.0f, "dB");
    addF ("airFreq",  "Aigus freq",      5000.0f, 16000.0f, 10000.0f, "Hz", 9000.0f);

    // Compresseur
    addB ("compOn",      "Compresseur",       true);
    addF ("compThresh",  "Comp seuil",        -60.0f, 0.0f, -18.0f, "dB");
    addF ("compRatio",   "Comp ratio",        1.0f, 20.0f, 3.0f, ":1", 4.0f);
    addF ("compAttack",  "Comp attaque",      0.5f, 100.0f, 10.0f, "ms", 10.0f);
    addF ("compRelease", "Comp release",      10.0f, 1000.0f, 120.0f, "ms", 150.0f);
    addF ("compMakeup",  "Comp makeup",       0.0f, 24.0f, 0.0f, "dB");

    // Bass enhancer
    addB ("enhOn",     "Basses+",           false);
    addF ("enhAmount", "Basses+ quantite",  0.0f, 1.0f, 0.3f);
    addF ("enhFreq",   "Basses+ freq",      40.0f, 200.0f, 100.0f, "Hz");

    // Reverb
    addB ("revOn",    "Reverb",          false);
    addF ("revSize",  "Reverb taille",   0.0f, 1.0f, 0.4f);
    addF ("revDamp",  "Reverb amorti",   0.0f, 1.0f, 0.5f);
    addF ("revMix",   "Reverb mix",      0.0f, 1.0f, 0.2f);
    addF ("revWidth", "Reverb largeur",  0.0f, 1.0f, 1.0f);

    // Limiteur + sortie
    addB ("limOn",      "Limiteur",        true);
    addF ("limThresh",  "Limiteur seuil",  -12.0f, 0.0f, -1.0f, "dB");
    addF ("limRelease", "Limiteur release", 10.0f, 500.0f, 100.0f, "ms", 100.0f);
    addF ("outGain",    "Gain sortie",     -24.0f, 24.0f, 0.0f, "dB");

    return l;
}

//==============================================================================
MixMasterAudioProcessor::MixMasterAudioProcessor()
    : AudioProcessor (BusesProperties()
                          .withInput  ("Input",  juce::AudioChannelSet::stereo(), true)
                          .withOutput ("Output", juce::AudioChannelSet::stereo(), true)),
      apvts (*this, nullptr, "PARAMS", createLayout())
{
}

bool MixMasterAudioProcessor::isBusesLayoutSupported (const BusesLayout& layouts) const
{
    const auto out = layouts.getMainOutputChannelSet();
    if (out != juce::AudioChannelSet::mono() && out != juce::AudioChannelSet::stereo())
        return false;
    return out == layouts.getMainInputChannelSet();
}

//==============================================================================
void MixMasterAudioProcessor::prepareToPlay (double sampleRate, int samplesPerBlock)
{
    sr = sampleRate;

    juce::dsp::ProcessSpec spec { sampleRate,
                                  (juce::uint32) juce::jmax (1, samplesPerBlock),
                                  (juce::uint32) juce::jmax (1, getTotalNumOutputChannels()) };

    inGain.prepare (spec);   inGain.setRampDurationSeconds (0.02);
    outGain.prepare (spec);  outGain.setRampDurationSeconds (0.02);
    makeupGain.prepare (spec); makeupGain.setRampDurationSeconds (0.02);

    for (auto* d : { &hpf, &sibBand, &lowShelf, &lowMid, &highMid, &highShelf, &enhLow, &enhHigh })
        d->prepare (spec);

    compressor.prepare (spec);
    reverb.prepare (spec);
    limiter.prepare (spec);

    workBuffer.setSize ((int) spec.numChannels, (int) spec.maximumBlockSize);
    sibEnv = 0.0f;

    updateFilters();
}

void MixMasterAudioProcessor::updateFilters()
{
    auto clampF = [this] (float f) { return juce::jlimit (10.0f, (float) (sr * 0.45), f); };
    auto dbToGain = [] (float db) { return juce::Decibels::decibelsToGain (db); };

    *hpf.state       = *Coeffs::makeHighPass (sr, clampF (get ("hpfFreq")));
    *sibBand.state   = *Coeffs::makeBandPass (sr, clampF (get ("deessFreq")), 1.2f);

    *lowShelf.state  = *Coeffs::makeLowShelf  (sr, clampF (get ("bassFreq")), 0.707f, dbToGain (get ("bassGain")));
    *lowMid.state    = *Coeffs::makePeakFilter (sr, clampF (get ("lmFreq")), get ("lmQ"), dbToGain (get ("lmGain")));
    *highMid.state   = *Coeffs::makePeakFilter (sr, clampF (get ("hmFreq")), get ("hmQ"), dbToGain (get ("hmGain")));
    *highShelf.state = *Coeffs::makeHighShelf (sr, clampF (get ("airFreq")), 0.707f, dbToGain (get ("airGain")));

    *enhLow.state    = *Coeffs::makeLowPass  (sr, clampF (get ("enhFreq")));
    *enhHigh.state   = *Coeffs::makeHighPass (sr, clampF (get ("enhFreq") * 1.5f));
}

//==============================================================================
void MixMasterAudioProcessor::processDeEsser (juce::AudioBuffer<float>& buffer)
{
    const int numCh = buffer.getNumChannels();
    const int n     = buffer.getNumSamples();

    workBuffer.setSize (numCh, n, false, false, true);
    for (int ch = 0; ch < numCh; ++ch)
        workBuffer.copyFrom (ch, 0, buffer, ch, 0, n);

    {
        juce::dsp::AudioBlock<float> wb (workBuffer);
        juce::dsp::ProcessContextReplacing<float> ctx (wb);
        sibBand.process (ctx);
    }

    const float thresh = get ("deessThresh");
    const float ratio  = juce::jmax (1.0f, get ("deessRatio"));
    const float atk    = std::exp (-1.0f / (0.001f * (float) sr));
    const float rel    = std::exp (-1.0f / (0.060f * (float) sr));

    for (int i = 0; i < n; ++i)
    {
        float level = 0.0f;
        for (int ch = 0; ch < numCh; ++ch)
            level = juce::jmax (level, std::abs (workBuffer.getReadPointer (ch)[i]));

        sibEnv = (level > sibEnv) ? atk * sibEnv + (1.0f - atk) * level
                                  : rel * sibEnv + (1.0f - rel) * level;

        const float db   = juce::Decibels::gainToDecibels (sibEnv, -100.0f);
        const float over = db - thresh;
        const float gr   = over > 0.0f ? over * (1.0f - 1.0f / ratio) : 0.0f;
        const float g    = juce::Decibels::decibelsToGain (-gr);

        for (int ch = 0; ch < numCh; ++ch)
            buffer.getWritePointer (ch)[i] -= workBuffer.getReadPointer (ch)[i] * (1.0f - g);
    }
}

void MixMasterAudioProcessor::processBassEnhancer (juce::AudioBuffer<float>& buffer)
{
    const int numCh = buffer.getNumChannels();
    const int n     = buffer.getNumSamples();

    workBuffer.setSize (numCh, n, false, false, true);
    for (int ch = 0; ch < numCh; ++ch)
        workBuffer.copyFrom (ch, 0, buffer, ch, 0, n);

    juce::dsp::AudioBlock<float> wb (workBuffer);
    juce::dsp::ProcessContextReplacing<float> ctx (wb);

    enhLow.process (ctx);

    for (int ch = 0; ch < numCh; ++ch)
    {
        auto* d = workBuffer.getWritePointer (ch);
        for (int i = 0; i < n; ++i)
            d[i] = std::tanh (4.0f * d[i]);
    }

    enhHigh.process (ctx); // garde uniquement les harmoniques

    const float amount = 0.5f * get ("enhAmount");
    for (int ch = 0; ch < numCh; ++ch)
        buffer.addFrom (ch, 0, workBuffer, ch, 0, n, amount);
}

//==============================================================================
void MixMasterAudioProcessor::processBlock (juce::AudioBuffer<float>& buffer, juce::MidiBuffer&)
{
    juce::ScopedNoDenormals noDenormals;

    const int n = buffer.getNumSamples();
    for (int ch = getTotalNumInputChannels(); ch < getTotalNumOutputChannels(); ++ch)
        buffer.clear (ch, 0, n);

    if (buffer.getNumChannels() < 1 || n < 1)
        return;

    updateFilters();

    juce::dsp::AudioBlock<float> block (buffer);
    juce::dsp::ProcessContextReplacing<float> ctx (block);

    // 1. Gain d'entree
    inGain.setGainDecibels (get ("inGain"));
    inGain.process (ctx);

    // 2. Passe-haut
    if (on ("hpfOn"))
        hpf.process (ctx);

    // 3. De-esser
    if (on ("deessOn"))
        processDeEsser (buffer);

    // 4. Egaliseur 4 bandes
    if (on ("eqOn"))
    {
        lowShelf.process (ctx);
        lowMid.process (ctx);
        highMid.process (ctx);
        highShelf.process (ctx);
    }

    // 5. Compresseur
    if (on ("compOn"))
    {
        compressor.setThreshold (get ("compThresh"));
        compressor.setRatio (get ("compRatio"));
        compressor.setAttack (get ("compAttack"));
        compressor.setRelease (get ("compRelease"));
        compressor.process (ctx);

        makeupGain.setGainDecibels (get ("compMakeup"));
        makeupGain.process (ctx);
    }

    // 6. Renfort des basses (harmoniques)
    if (on ("enhOn") && get ("enhAmount") > 0.001f)
        processBassEnhancer (buffer);

    // 7. Reverb
    if (on ("revOn"))
    {
        juce::dsp::Reverb::Parameters p;
        p.roomSize   = get ("revSize");
        p.damping    = get ("revDamp");
        p.wetLevel   = get ("revMix");
        p.dryLevel   = 1.0f - get ("revMix");
        p.width      = get ("revWidth");
        p.freezeMode = 0.0f;
        reverb.setParameters (p);
        reverb.process (ctx);
    }

    // 8. Limiteur
    if (on ("limOn"))
    {
        limiter.setThreshold (get ("limThresh"));
        limiter.setRelease (get ("limRelease"));
        limiter.process (ctx);
    }

    // 9. Gain de sortie
    outGain.setGainDecibels (get ("outGain"));
    outGain.process (ctx);
}

//==============================================================================
juce::AudioProcessorEditor* MixMasterAudioProcessor::createEditor()
{
    return new MixMasterAudioProcessorEditor (*this);
}

void MixMasterAudioProcessor::getStateInformation (juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    std::unique_ptr<juce::XmlElement> xml (state.createXml());
    copyXmlToBinary (*xml, destData);
}

void MixMasterAudioProcessor::setStateInformation (const void* data, int sizeInBytes)
{
    std::unique_ptr<juce::XmlElement> xml (getXmlFromBinary (data, sizeInBytes));
    if (xml != nullptr && xml->hasTagName (apvts.state.getType()))
        apvts.replaceState (juce::ValueTree::fromXml (*xml));
}

juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new MixMasterAudioProcessor();
}
