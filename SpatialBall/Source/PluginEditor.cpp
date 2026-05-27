#include "PluginEditor.h"

// ──────────────────────────────────────────────────────────────────────────────
//  Couleurs
// ──────────────────────────────────────────────────────────────────────────────
static const juce::Colour BG        { 0xff000000 };
static const juce::Colour GREEN_BASE{ 0xff00d241 }; // vert wireframe de base
static const juce::Colour TEXT_COL  { 0x7700cc44 };

// ──────────────────────────────────────────────────────────────────────────────
//  SphereComponent
// ──────────────────────────────────────────────────────────────────────────────
SphereComponent::SphereComponent(juce::AudioProcessorValueTreeState& a)
    : apvts(a)
{
    setMouseCursor(juce::MouseCursor::CrosshairCursor);
}

void SphereComponent::resized()
{
    auto b = getLocalBounds().toFloat();
    cx = b.getCentreX();
    cy = b.getCentreY() - 8.0f;
    sphereRadius = juce::jmin(b.getWidth(), b.getHeight()) * 0.42f;
}

void SphereComponent::setPosition(float x, float y, float z)
{
    if (x != posX || y != posY || z != posZ)
    {
        posX = x; posY = y; posZ = z;
        repaint();
    }
}

// ── Helpers paramètres ────────────────────────────────────────────────────────
void SphereComponent::setParamX(float v)
{
    if (auto* p = apvts.getParameter("posX"))
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-1.0f, 1.0f, v)));
}
void SphereComponent::setParamY(float v)
{
    if (auto* p = apvts.getParameter("posY"))
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(-1.0f, 1.0f, v)));
}
void SphereComponent::setParamZ(float v)
{
    if (auto* p = apvts.getParameter("posZ"))
        p->setValueNotifyingHost(p->convertTo0to1(juce::jlimit(0.0f, 1.0f, v)));
}

void SphereComponent::updateXYFromMouse(int mouseX, int mouseY)
{
    float dx = (mouseX - cx) / sphereRadius;
    float dy = -(mouseY - cy) / sphereRadius;
    float len = std::sqrt(dx * dx + dy * dy);
    if (len > 1.0f) { dx /= len; dy /= len; }
    setParamX(dx);
    setParamY(dy);
}

// ── Évènements souris ─────────────────────────────────────────────────────────
void SphereComponent::mouseDown(const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        dragStartMouseY = e.y;
        dragStartZ      = posZ;
    }
    else
    {
        updateXYFromMouse(e.x, e.y);
    }
}

void SphereComponent::mouseDrag(const juce::MouseEvent& e)
{
    if (e.mods.isRightButtonDown())
    {
        float dz = (dragStartMouseY - e.y) / (sphereRadius * 1.5f);
        setParamZ(dragStartZ + dz);
    }
    else
    {
        updateXYFromMouse(e.x, e.y);
    }
}

void SphereComponent::mouseWheelMove(const juce::MouseEvent&,
                                      const juce::MouseWheelDetails& wheel)
{
    setParamZ(posZ + wheel.deltaY * 0.08f);
}

void SphereComponent::mouseDoubleClick(const juce::MouseEvent&)
{
    setParamX(0.0f);
    setParamY(0.0f);
    setParamZ(0.75f);
}

// ── Paint ─────────────────────────────────────────────────────────────────────
void SphereComponent::paint(juce::Graphics& g)
{
    g.fillAll(BG);
    drawWireframe(g);
    drawSourceDot(g);
    drawLabels(g);
}

void SphereComponent::drawWireframe(juce::Graphics& g)
{
    // Pulsation "radioactive" très subtile basée sur le temps actuel
    const float t = (float)(animTime);
    const float pulse  = 0.38f + 0.13f * std::sin(t * 1.15f);
    const float pulse2 = 0.38f + 0.13f * std::sin(t * 1.15f + 1.2f); // légèrement décalé

    // Découpage au cercle de la sphère
    juce::Path clip;
    clip.addEllipse(cx - sphereRadius, cy - sphereRadius,
                    sphereRadius * 2.0f, sphereRadius * 2.0f);
    g.saveState();
    g.reduceClipRegion(clip);

    g.setColour(GREEN_BASE.withAlpha(pulse));

    // ── Lignes de latitude ──
    for (float lat : { -0.70f, -0.45f, -0.20f, 0.0f, 0.20f, 0.45f, 0.70f })
    {
        float cosLat = std::sqrt(1.0f - lat * lat);
        float w = sphereRadius * cosLat;
        float h = w * 0.30f;
        float y = cy + lat * sphereRadius;
        g.drawEllipse(cx - w, y - h, w * 2.0f, h * 2.0f, 1.25f);
    }

    // ── Méridiens ──
    const float step = juce::MathConstants<float>::pi / 7.0f;
    for (float t2 = 0.0f; t2 < juce::MathConstants<float>::halfPi; t2 += step)
    {
        float w = sphereRadius * std::cos(t2);
        if (w < 1.5f) continue;
        g.drawEllipse(cx - w, cy - sphereRadius, w * 2.0f, sphereRadius * 2.0f, 1.25f);
    }
    // Méridien vertical
    g.drawLine(cx, cy - sphereRadius, cx, cy + sphereRadius, 1.25f);

    g.restoreState();

    // Anneau extérieur — pulsation légèrement décalée
    g.setColour(GREEN_BASE.withAlpha(pulse2 * 0.48f));
    g.drawEllipse(cx - sphereRadius, cy - sphereRadius,
                  sphereRadius * 2.0f, sphereRadius * 2.0f, 1.1f);
}

void SphereComponent::drawSourceDot(juce::Graphics& g)
{
    float dotX = cx + posX * sphereRadius;
    float dotY = cy - posY * sphereRadius;
    float dotR  = 5.0f + posZ * 12.0f;

    // ── Gradient sphérique jaune foncé / doré ──────────────────────────────
    // Source de lumière en haut à gauche → sombre en bas à droite
    juce::ColourGradient grad(
        juce::Colour(0xfff0d050), dotX - dotR * 0.38f, dotY - dotR * 0.42f,
        juce::Colour(0xff3a1e00), dotX + dotR * 0.15f, dotY + dotR * 0.20f,
        true // radial
    );
    grad.addColour(0.18, juce::Colour(0xffd4a010)); // jaune-or
    grad.addColour(0.55, juce::Colour(0xffa07008)); // ocre chaud

    g.setGradientFill(grad);
    g.fillEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f);

    // Contour sombre fin pour délimiter la bille du fond noir
    g.setColour(juce::Colour(0xff1e0a00).withAlpha(0.75f));
    g.drawEllipse(dotX - dotR, dotY - dotR, dotR * 2.0f, dotR * 2.0f, 1.2f);

    // Reflet spéculaire principal (ellipse lumineuse haut-gauche)
    g.setColour(juce::Colour(0xfffffab4).withAlpha(0.52f));
    g.fillEllipse(dotX - dotR * 0.55f, dotY - dotR * 0.60f,
                  dotR * 0.48f, dotR * 0.32f);

    // Micro-reflet secondaire (effet vernis)
    g.setColour(juce::Colour(0xffffffdc).withAlpha(0.35f));
    g.fillEllipse(dotX - dotR * 0.28f, dotY - dotR * 0.66f,
                  dotR * 0.20f, dotR * 0.14f);
}

void SphereComponent::drawLabels(juce::Graphics& g)
{
    g.setColour(TEXT_COL);
    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 10.0f, juce::Font::plain));
    g.drawText(
        juce::String("Az ") + juce::String(posX, 2) +
        "   El " + juce::String(posY, 2) +
        "   Dist " + juce::String(posZ, 2),
        0, getHeight() - 18, getWidth(), 16,
        juce::Justification::centred);
}

// ──────────────────────────────────────────────────────────────────────────────
//  SpatialBallAudioProcessorEditor
// ──────────────────────────────────────────────────────────────────────────────
SpatialBallAudioProcessorEditor::SpatialBallAudioProcessorEditor(
    SpatialBallAudioProcessor& p)
    : AudioProcessorEditor(&p),
      audioProcessor(p),
      sphere(p.apvts)
{
    addAndMakeVisible(sphere);
    setSize(400, 420);
    setResizable(false, false);

    // 60 fps pour une animation de pulsation fluide
    startTimerHz(60);
    animStartTime = juce::Time::getMillisecondCounterHiRes() * 0.001;
}

SpatialBallAudioProcessorEditor::~SpatialBallAudioProcessorEditor()
{
    stopTimer();
}

void SpatialBallAudioProcessorEditor::paint(juce::Graphics& g)
{
    g.fillAll(BG);

    // "BOWLS" en vert, lettres espacées, style monospace
    g.setColour(juce::Colour(0xff22dd66));
    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 14.0f,
                         juce::Font::bold));
    g.drawText("BOWLS", 16, 8, getWidth(), 18, juce::Justification::left);

    // "by Lir-6" à droite, très discret
    g.setColour(juce::Colour(0xff1a4428));
    g.setFont(juce::Font(juce::Font::getDefaultMonospacedFontName(), 9.0f,
                         juce::Font::plain));
    g.drawText("by Lir-6", 0, 8, getWidth() - 14, 18, juce::Justification::right);

    // Séparateur horizontal fin
    g.setColour(juce::Colour(0xff0c180c));
    g.drawLine(0.0f, 28.0f, (float)getWidth(), 28.0f, 1.0f);
}

void SpatialBallAudioProcessorEditor::resized()
{
    sphere.setBounds(0, 29, getWidth(), getHeight() - 29);
}

void SpatialBallAudioProcessorEditor::timerCallback()
{
    // Temps écoulé depuis l'ouverture du plugin (pour l'animation)
    double now = juce::Time::getMillisecondCounterHiRes() * 0.001;
    sphere.animTime = now - animStartTime;

    // Lecture des paramètres (automations DAW)
    float x = *audioProcessor.apvts.getRawParameterValue("posX");
    float y = *audioProcessor.apvts.getRawParameterValue("posY");
    float z = *audioProcessor.apvts.getRawParameterValue("posZ");
    sphere.setPosition(x, y, z);

    // Repaint pour l'animation, même si la position n'a pas changé
    sphere.repaint();
}

juce::AudioProcessorEditor* SpatialBallAudioProcessor::createEditor()
{
    return new SpatialBallAudioProcessorEditor(*this);
}
