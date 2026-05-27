#pragma once
#include <JuceHeader.h>

// ==============================================================================
// SpatialBall — Spatialisateur 3D simple
// Paramètres : posX (gauche/droite), posY (bas/haut), posZ (distance)
// ==============================================================================
class SpatialBallAudioProcessor : public juce::AudioProcessor
{
public:
    SpatialBallAudioProcessor();
    ~SpatialBallAudioProcessor() override;

    // ---- Cycle de vie du plugin -----------------------------------------------
    void prepareToPlay(double sampleRate, int samplesPerBlock) override;
    void releaseResources() override;
    bool isBusesLayoutSupported(const BusesLayout& layouts) const override;
    void processBlock(juce::AudioBuffer<float>&, juce::MidiBuffer&) override;

    // ---- Éditeur --------------------------------------------------------------
    juce::AudioProcessorEditor* createEditor() override;
    bool hasEditor() const override { return true; }

    // ---- Infos plugin ---------------------------------------------------------
    const juce::String getName() const override { return JucePlugin_Name; }
    bool acceptsMidi()  const override { return false; }
    bool producesMidi() const override { return false; }
    bool isMidiEffect() const override { return false; }
    double getTailLengthSeconds() const override { return 0.0; }

    // ---- Programmes (non utilisés) --------------------------------------------
    int getNumPrograms() override { return 1; }
    int getCurrentProgram() override { return 0; }
    void setCurrentProgram(int) override {}
    const juce::String getProgramName(int) override { return {}; }
    void changeProgramName(int, const juce::String&) override {}

    // ---- Sauvegarde d'état ---------------------------------------------------
    void getStateInformation(juce::MemoryBlock& destData) override;
    void setStateInformation(const void* data, int sizeInBytes) override;

    // ---- APVTS (paramètres automatisables) -----------------------------------
    juce::AudioProcessorValueTreeState apvts;
    static juce::AudioProcessorValueTreeState::ParameterLayout createParameterLayout();

private:
    // Gains lissés (évite les clics lors des changements rapides)
    juce::SmoothedValue<float> leftGainSmoothed;
    juce::SmoothedValue<float> rightGainSmoothed;

    // Filtre passe-bas pour simuler l'absorption de l'air avec la distance
    juce::IIRFilter lowPassFilter;

    // Buffer mono pré-alloué (pas d'allocation dans le thread audio)
    juce::AudioBuffer<float> monoBuffer;

    double currentSampleRate = 44100.0;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialBallAudioProcessor)
};
