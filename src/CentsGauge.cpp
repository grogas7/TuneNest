#include "CentsGauge.h"

#include "TunerLookAndFeel.h"

CentsGauge::CentsGauge()
{
    setInterceptsMouseClicks (false, false);
}

void CentsGauge::setCents (std::optional<double> newCents)
{
    if (cents != newCents)
    {
        cents = newCents;
        repaint();
    }
}

void CentsGauge::paint (juce::Graphics& g)
{
    constexpr auto kLabelWidth = 36.0f;

    // Room for the outermost labels, which are centred on the ends of the scale.
    auto bounds = getLocalBounds().toFloat().reduced (kLabelWidth * 0.5f, 0.0f);
    const auto labels = bounds.removeFromBottom (18.0f);
    const auto bar = bounds.withSizeKeepingCentre (bounds.getWidth(), 14.0f);

    const auto toX = [&bar] (double value)
    {
        return juce::jmap ((float) value, -50.0f, 50.0f, bar.getX(), bar.getRight());
    };

    const auto drawZone = [&] (double from, double to, float alpha)
    {
        g.setColour (tuning::getColour (0.5 * (from + to)).withAlpha (cents.has_value() ? alpha : alpha * 0.4f));
        g.fillRect (juce::Rectangle<float>::leftTopRightBottom (toX (from), bar.getY(), toX (to), bar.getBottom()));
    };

    {
        const juce::Graphics::ScopedSaveState saved (g);
        juce::Path outline;
        outline.addRoundedRectangle (bar, 4.0f);
        g.reduceClipRegion (outline);

        drawZone (-50.0, -tuning::kFarOffCents, 0.35f);
        drawZone (-tuning::kFarOffCents, -tuning::kInTuneCents, 0.4f);
        drawZone (-tuning::kInTuneCents, tuning::kInTuneCents, 0.7f);
        drawZone (tuning::kInTuneCents, tuning::kFarOffCents, 0.4f);
        drawZone (tuning::kFarOffCents, 50.0, 0.35f);
    }

    g.setFont (makeFont (13.0f));

    for (int tick = -50; tick <= 50; tick += 5)
    {
        const auto isMajor = tick % 25 == 0;
        const auto x = toX (tick);

        g.setColour (isMajor ? palette::secondaryText : palette::border);
        g.fillRect (x - 0.5f, bar.getBottom() + 3.0f, 1.0f, isMajor ? 7.0f : 4.0f);

        if (isMajor)
        {
            g.setColour (palette::mutedText);
            g.drawText ((tick > 0 ? "+" : "") + juce::String (tick), labels.withX (x - kLabelWidth * 0.5f).withWidth (kLabelWidth),
                        juce::Justification::centredBottom);
        }
    }

    if (cents.has_value())
    {
        const auto needle = juce::Rectangle<float> (5.0f, 34.0f).withCentre ({ toX (*cents), bar.getCentreY() });

        // The dark edge keeps the needle visible on a zone of its own colour.
        g.setColour (palette::well);
        g.fillRoundedRectangle (needle.expanded (2.0f), 4.5f);
        g.setColour (tuning::getColour (*cents));
        g.fillRoundedRectangle (needle, 2.5f);
    }
}
