#include "PluginProcessor.h"
#include "PluginEditor.h"

// ==============================================================================
SpatialBallAudioProcessor::SpatialBallAudioProcessor()
    : AudioProcessor(BusesProperties()
          .withInput ("Input",  juce::AudioChannelSet::stereo(), true)
          .withOutput("Output", juce::AudioChannelSet::stereo(), true)),
      apvts(*this, nullptr, "SpatialBallState", createParameterLayout())
{
}

SpatialBallAudioProcessor::~SpatialBallAudioProcessor() {}

// ==============================================================================
juce::AudioProcessorValueTreeState::ParameterLayout
SpatialBallAudioProcessor::createParameterLayout()
{
    std::vector<std::unique_ptr<juce::RangedAudioParameter>> params;

    // Azimut : gauche (-1) ↔ droite (+1)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "posX", 1 }, "Azimut",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("L/R")));

    // Élévation : bas (-1) ↔ haut (+1)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "posY", 1 }, "Elevation",
        juce::NormalisableRange<float>(-1.0f, 1.0f, 0.001f), 0.0f,
        juce::AudioParameterFloatAttributes().withLabel("D/H")));

    // Distance : loin (0) ↔ proche (1)
    params.push_back(std::make_unique<juce::AudioParameterFloat>(
        juce::ParameterID{ "posZ", 1 }, "Distance",
        juce::NormalisableRange<float>(0.0f, 1.0f, 0.001f), 0.75f,
        juce::AudioParameterFloatAttributes().withLabel("dist")));

    return { params.begin(), params.end() };
}

// ==============================================================================
bool SpatialBallAudioProcessor::isBusesLayoutSupported(const BusesLayout& layouts) const
{
    // On accepte stereo ou mono en entrée, stereo obligatoire en sortie
    if (layouts.getMainOutputChannelSet() != juce::AudioChannelSet::stereo())
        return false;

    auto inSet = layouts.getMainInputChannelSet();
    return (inSet == juce::AudioChannelSet::stereo() ||
            inSet == juce::AudioChannelSet::mono());
}

// ==============================================================================
void SpatialBallAudioProcessor::prepareToPlay(double sampleRate, int samplesPerBlock)
{
    currentSampleRate = sampleRate;

    // Lissage 50 ms pour éviter tout clic lors des automations
    const double smoothMs = 0.05;
    leftGainSmoothed.reset(sampleRate, smoothMs);
    rightGainSmoothed.reset(sampleRate, smoothMs);

    // Valeurs initiales (centre → gains égaux)
    leftGainSmoothed.setCurrentAndTargetValue(0.707f);
    rightGainSmoothed.setCurrentAndTargetValue(0.707f);

    // Pré-allocer le buffer mono
    monoBuffer.setSize(1, samplesPerBlock);
    monoBuffer.clear();

    // Filtre passe-bas initialisé à 20 kHz (transparent par défaut)
    auto coeff = juce::IIRCoefficients::makeLowPass(sampleRate, 20000.0, 0.707);
    lowPassFilter.setCoefficients(coeff);
    lowPassFilter.reset();
}

void SpatialBallAudioProcessor::releaseResources()
{
    lowPassFilter.reset();
}

// ==============================================================================
void SpatialBallAudioProcessor::processBlock(juce::AudioBuffer<float>& buffer,
                                              juce::MidiBuffer& /*midiMessages*/)
{
    juce::ScopedNoDenormals noDenormals;

    const int numIn   = getTotalNumInputChannels();
    const int numOut  = getTotalNumOutputChannels();
    const int nSamples = buffer.getNumSamples();

    // Silence les canaux de sortie supplémentaires
    for (int ch = numIn; ch < numOut; ++ch)
        buffer.clear(ch, 0, nSamples);

    if (numIn == 0 || numOut < 2) return;

    // ------------------------------------------------------------------
    // Lecture des paramètres
    // ------------------------------------------------------------------
    const float posX = *apvts.getRawParameterValue("posX"); // [-1, 1]
    const float posY = *apvts.getRawParameterValue("posY"); // [-1, 1]
    const float posZ = *apvts.getRawParameterValue("posZ"); // [ 0, 1]

    // ------------------------------------------------------------------
    // Calcul des gains cibles
    // ------------------------------------------------------------------

    // Panning equal-power (loi cosinus/sinus)
    // posX=-1 → tout à gauche, posX=+1 → tout à droite
    const float angle = (posX + 1.0f) * 0.5f * juce::MathConstants<float>::halfPi;
    const float panL  = std::cos(angle); // 1 → 0.707 → 0
    const float panR  = std::sin(angle); // 0 → 0.707 → 1

    // Atténuation de distance : proche=1.0, loin=0.15
    const float distGain = posZ * 0.85f + 0.15f;

    // Coloration d'élévation : +15% en haut, -15% en bas (subtil)
    const float elevGain = 1.0f + posY * 0.15f;

    // Mise à jour des cibles lissées
    leftGainSmoothed.setTargetValue (panL * distGain * elevGain);
    rightGainSmoothed.setTargetValue(panR * distGain * elevGain);

    // ------------------------------------------------------------------
    // Mise à jour du filtre passe-bas (absorption de l'air)
    // posZ=0 (loin) → coupure à 800 Hz (son étouffé)
    // posZ=1 (près) → coupure à 20 kHz (transparent)
    // ------------------------------------------------------------------
    const float cutoffHz = 800.0f * std::pow(25.0f, posZ); // 800 → 20000 Hz
    auto lpCoeff = juce::IIRCoefficients::makeLowPass(
        currentSampleRate, (double)juce::jlimit(200.0f, 20000.0f, cutoffHz), 0.707);
    lowPassFilter.setCoefficients(lpCoeff);

    // ------------------------------------------------------------------
    // Sommation stéréo → mono
    // ------------------------------------------------------------------
    monoBuffer.setSize(1, nSamples, false, false, true); // avoidReallocating=true
    monoBuffer.clear();

    const float monoGain = 1.0f / (float)std::min(numIn, 2);
    for (int ch = 0; ch < std::min(numIn, 2); ++ch)
        monoBuffer.addFrom(0, 0, buffer, ch, 0, nSamples, monoGain);

    // ------------------------------------------------------------------
    // Application du filtre passe-bas sur le signal mono
    // ------------------------------------------------------------------
    lowPassFilter.processSamples(monoBuffer.getWritePointer(0), nSamples);

    // ------------------------------------------------------------------
    // Distribution stéréo avec gains lissés (sample par sample)
    // ------------------------------------------------------------------
    buffer.clear();
    const float* mono = monoBuffer.getReadPointer(0);
    float* outL = buffer.getWritePointer(0);
    float* outR = buffer.getWritePointer(1);

    for (int i = 0; i < nSamples; ++i)
    {
        const float lg = leftGainSmoothed.getNextValue();
        const float rg = rightGainSmoothed.getNextValue();
        outL[i] = mono[i] * lg;
        outR[i] = mono[i] * rg;
    }
}

// ==============================================================================
// Sauvegarde / Restauration de l'état
// ==============================================================================
void SpatialBallAudioProcessor::getStateInformation(juce::MemoryBlock& destData)
{
    auto state = apvts.copyState();
    if (auto xml = state.createXml())
        copyXmlToBinary(*xml, destData);
}

void SpatialBallAudioProcessor::setStateInformation(const void* data, int sizeInBytes)
{
    if (auto xml = getXmlFromBinary(data, sizeInBytes))
        if (xml->hasTagName(apvts.state.getType()))
            apvts.replaceState(juce::ValueTree::fromXml(*xml));
}

// ==============================================================================
// Point d'entrée JUCE
// ==============================================================================
juce::AudioProcessor* JUCE_CALLTYPE createPluginFilter()
{
    return new SpatialBallAudioProcessor();
}
