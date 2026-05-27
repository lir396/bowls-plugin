#pragma once
#include <JuceHeader.h>
#include "PluginProcessor.h"

// ==============================================================================
// SphereComponent — La boule 3D interactive
// ==============================================================================
class SphereComponent : public juce::Component
{
public:
    explicit SphereComponent(juce::AudioProcessorValueTreeState& apvts);
    ~SphereComponent() override = default;

    void paint(juce::Graphics& g) override;
    void resized() override;

    void mouseDown(const juce::MouseEvent& e) override;
    void mouseDrag(const juce::MouseEvent& e) override;
    void mouseWheelMove(const juce::MouseEvent& e,
                        const juce::MouseWheelDetails& wheel) override;
    void mouseDoubleClick(const juce::MouseEvent& e) override;

    // Mise à jour des valeurs affichées (appelée par le timer de l'éditeur)
    void setPosition(float x, float y, float z);

    // Temps pour l'animation de pulsation (en secondes)
    double animTime = 0.0;

private:
    juce::AudioProcessorValueTreeState& apvts;

    float posX = 0.0f;
    float posY = 0.0f;
    float posZ = 0.75f;

    // Pour le drag sur Z (clic droit)
    int   dragStartMouseY = 0;
    float dragStartZ      = 0.75f;

    // Géométrie de la sphère (calculée dans resized())
    float cx = 0, cy = 0, sphereRadius = 1;

    void  setParamX(float v);
    void  setParamY(float v);
    void  setParamZ(float v);
    void  updateXYFromMouse(int mouseX, int mouseY);

    // Dessin
    void drawSphere(juce::Graphics& g);
    void drawGridLines(juce::Graphics& g);
    void drawSourceDot(juce::Graphics& g);
    void drawLabels(juce::Graphics& g);

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SphereComponent)
};

// ==============================================================================
// SpatialBallAudioProcessorEditor — Fenêtre principale
// ==============================================================================
class SpatialBallAudioProcessorEditor : public juce::AudioProcessorEditor,
                                         public juce::Timer
{
public:
    explicit SpatialBallAudioProcessorEditor(SpatialBallAudioProcessor&);
    ~SpatialBallAudioProcessorEditor() override;

    void paint(juce::Graphics&) override;
    void resized() override;
    void timerCallback() override;

private:
    SpatialBallAudioProcessor& audioProcessor;
    SphereComponent sphere;
    double animStartTime = 0.0; // référence de temps pour l'animation

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR(SpatialBallAudioProcessorEditor)
};
