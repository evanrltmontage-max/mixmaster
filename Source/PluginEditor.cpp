#include "PluginEditor.h"

namespace
{
    constexpr int itemW = 82;
    constexpr int rowH  = 140;
    constexpr int top   = 44;
    constexpr int numRows = 4;
}

MixMasterAudioProcessorEditor::MixMasterAudioProcessorEditor (MixMasterAudioProcessor& p)
    : AudioProcessorEditor (&p), proc (p)
{
    struct Spec { int row; const char* section; const char* id; const char* label; bool toggle; };

    const Spec specs[] =
    {
        // Ligne 0
        { 0, "ENTREE",    "inGain",      "Gain",        false },
        { 0, "ENTREE",    "hpfOn",       "Passe-haut",  true  },
        { 0, "ENTREE",    "hpfFreq",     "Freq",        false },

        { 0, "DE-ESSER",  "deessOn",     "Actif",       true  },
        { 0, "DE-ESSER",  "deessFreq",   "Freq",        false },
        { 0, "DE-ESSER",  "deessThresh", "Seuil",       false },
        { 0, "DE-ESSER",  "deessRatio",  "Ratio",       false },

        { 0, "BASSES+",   "enhOn",       "Actif",       true  },
        { 0, "BASSES+",   "enhAmount",   "Quantite",    false },
        { 0, "BASSES+",   "enhFreq",     "Freq",        false },

        // Ligne 1
        { 1, "EGALISEUR", "eqOn",        "Actif",       true  },
        { 1, "EGALISEUR", "bassGain",    "Basses",      false },
        { 1, "EGALISEUR", "bassFreq",    "Freq",        false },
        { 1, "EGALISEUR", "lmGain",      "Bas-med",     false },
        { 1, "EGALISEUR", "lmFreq",      "Freq",        false },
        { 1, "EGALISEUR", "lmQ",         "Q",           false },
        { 1, "EGALISEUR", "hmGain",      "Haut-med",    false },
        { 1, "EGALISEUR", "hmFreq",      "Freq",        false },
        { 1, "EGALISEUR", "hmQ",         "Q",           false },
        { 1, "EGALISEUR", "airGain",     "Aigus",       false },
        { 1, "EGALISEUR", "airFreq",     "Freq",        false },

        // Ligne 2
        { 2, "COMPRESSEUR", "compOn",      "Actif",     true  },
        { 2, "COMPRESSEUR", "compThresh",  "Seuil",     false },
        { 2, "COMPRESSEUR", "compRatio",   "Ratio",     false },
        { 2, "COMPRESSEUR", "compAttack",  "Attaque",   false },
        { 2, "COMPRESSEUR", "compRelease", "Release",   false },
        { 2, "COMPRESSEUR", "compMakeup",  "Makeup",    false },

        { 2, "LIMITEUR",  "limOn",       "Actif",       true  },
        { 2, "LIMITEUR",  "limThresh",   "Seuil",       false },
        { 2, "LIMITEUR",  "limRelease",  "Release",     false },

        { 2, "SORTIE",    "outGain",     "Gain",        false },

        // Ligne 3
        { 3, "REVERB",    "revOn",       "Actif",       true  },
        { 3, "REVERB",    "revSize",     "Taille",      false },
        { 3, "REVERB",    "revDamp",     "Amorti",      false },
        { 3, "REVERB",    "revMix",      "Mix",         false },
        { 3, "REVERB",    "revWidth",    "Largeur",     false },
    };

    for (const auto& s : specs)
    {
        auto c = std::make_unique<Control>();
        c->row     = s.row;
        c->section = s.section;
        c->toggle  = s.toggle;

        if (s.toggle)
        {
            c->button.setButtonText (s.label);
            addAndMakeVisible (c->button);
            c->buttonAtt = std::make_unique<ButtonAttachment> (proc.apvts, s.id, c->button);
        }
        else
        {
            c->slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
            c->slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, 74, 16);
            c->label.setText (s.label, juce::dontSendNotification);
            c->label.setJustificationType (juce::Justification::centred);
            addAndMakeVisible (c->slider);
            addAndMakeVisible (c->label);
            c->sliderAtt = std::make_unique<SliderAttachment> (proc.apvts, s.id, c->slider);
        }

        controls.push_back (std::move (c));
    }

    setSize (960, top + numRows * rowH + 10);
}

void MixMasterAudioProcessorEditor::paint (juce::Graphics& g)
{
    g.fillAll (juce::Colour (0xff1b1d22));

    g.setColour (juce::Colours::white);
    g.setFont (juce::FontOptions (22.0f, juce::Font::bold));
    g.drawText ("MixMaster One - chaine de mixage audio", 14, 8, getWidth() - 28, 28,
                juce::Justification::centredLeft);

    for (const auto& h : headers)
    {
        g.setColour (juce::Colour (0xff4fc3f7));
        g.setFont (juce::FontOptions (13.0f, juce::Font::bold));
        g.drawText (h.text, h.area.getX(), h.area.getY(), h.area.getWidth(), 16,
                    juce::Justification::centredLeft);
        g.setColour (juce::Colour (0xff3a3f4b));
        g.fillRect (h.area.getX(), h.area.getY() + 17, h.area.getWidth(), 1);
    }
}

void MixMasterAudioProcessorEditor::resized()
{
    headers.clear();

    for (int row = 0; row < numRows; ++row)
    {
        int x = 12;
        const int y = top + row * rowH;
        juce::String last;

        for (auto& c : controls)
        {
            if (c->row != row)
                continue;

            if (c->section != last)
            {
                if (last.isNotEmpty())
                {
                    headers.back().area.setRight (x);
                    x += 14;
                }
                headers.push_back ({ c->section, { x, y, 0, 18 } });
                last = c->section;
            }

            if (c->toggle)
            {
                c->button.setBounds (x + 2, y + 30, itemW - 4, 24);
            }
            else
            {
                c->label.setBounds (x, y + 22, itemW, 16);
                c->slider.setBounds (x, y + 38, itemW, 96);
            }
            x += itemW;
        }

        if (! headers.empty() && last.isNotEmpty())
            headers.back().area.setRight (x);
    }

    repaint();
}
