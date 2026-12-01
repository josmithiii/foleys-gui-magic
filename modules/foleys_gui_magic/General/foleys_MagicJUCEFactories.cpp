/*
 ==============================================================================
    Copyright (c) 2019-2023 Foleys Finest Audio - Daniel Walz
    All rights reserved.

    **BSD 3-Clause License**

    Redistribution and use in source and binary forms, with or without modification,
    are permitted provided that the following conditions are met:
    1. Redistributions of source code must retain the above copyright notice, this
       list of conditions and the following disclaimer.
    2. Redistributions in binary form must reproduce the above copyright notice,
       this list of conditions and the following disclaimer in the documentation
       and/or other materials provided with the distribution.
    3. Neither the name of the copyright holder nor the names of its contributors
       may be used to endorse or promote products derived from this software without
       specific prior written permission.

 ==============================================================================

    THIS SOFTWARE IS PROVIDED BY THE COPYRIGHT HOLDERS AND CONTRIBUTORS "AS IS" AND
    ANY EXPRESS OR IMPLIED WARRANTIES, INCLUDING, BUT NOT LIMITED TO, THE IMPLIED
    WARRANTIES OF MERCHANTABILITY AND FITNESS FOR A PARTICULAR PURPOSE ARE DISCLAIMED.
    IN NO EVENT SHALL THE COPYRIGHT HOLDER OR CONTRIBUTORS BE LIABLE FOR ANY DIRECT,
    INDIRECT, INCIDENTAL, SPECIAL, EXEMPLARY, OR CONSEQUENTIAL DAMAGES (INCLUDING,
    BUT NOT LIMITED TO, PROCUREMENT OF SUBSTITUTE GOODS OR SERVICES; LOSS OF USE,
    DATA, OR PROFITS; OR BUSINESS INTERRUPTION) HOWEVER CAUSED AND ON ANY THEORY OF
    LIABILITY, WHETHER IN CONTRACT, STRICT LIABILITY, OR TORT (INCLUDING NEGLIGENCE
    OR OTHERWISE) ARISING IN ANY WAY OUT OF THE USE OF THIS SOFTWARE, EVEN IF ADVISED
    OF THE POSSIBILITY OF SUCH DAMAGE.
 ==============================================================================
 */

#include <juce_audio_utils/juce_audio_utils.h>

#include <iostream>   // std::cerr, for the unregistered-onClick report below
#include <set>

#include "foleys_MagicGUIBuilder.h"
#include "foleys_StringDefinitions.h"
#include "../Widgets/foleys_AutoOrientationSlider.h"
#include "../Widgets/foleys_XYDragComponent.h"
#include "../Widgets/foleys_XYDragComponentJOS.h"
#include "../Widgets/foleys_MagicLevelMeter.h"
#include "../Widgets/foleys_MagicPlotComponent.h"
#include "../Widgets/foleys_MagicAudioPlotComponent.h"
#include "../Widgets/foleys_MidiLearnComponent.h"
#include "../Widgets/foleys_MidiDisplayComponentJOS.h"
#include "../Widgets/foleys_MidiDrumpadComponent.h"
#include "../Helpers/foleys_PopupMenuHelper.h"

#pragma once

namespace foleys
{

//==============================================================================
// JOS: reserve right-click (and ctrl-click, and a two-finger tap) for the self-teaching GUI's
// parameter-help popup (jos::ParamHelp): Widgets/foleys_SecondaryClickIsHelp.h says how and why.
// Without it a right-click on a ToggleButton toggled it (and on a ComboBox opened the value menu)
// instead of only showing the doc callout.  BEGIN JOS (fxpanel tips, 2026-12-01): the press is
// ignored WHOLE (down, drag, up, double-click) - ignoring only the mouseDown let a right-press that
// moved arm a button through Button::mouseDrag and click it on the mouse-up; and a TextButton bound
// to a parameter (a toggle or a radio button) is reserved too.  A TextButton that runs an ACTION
// keeps its old behaviour (jos::ParamHelp withholds its popup and cancels its click in Edit).
using HelpableToggleButton = SecondaryClickIsHelp<juce::ToggleButton>;
using HelpableComboBox = SecondaryClickIsHelp<juce::ComboBox>;

class HelpableTextButton : public SecondaryClickIsHelp<juce::TextButton>
{
public:
    /** Reserved only when it toggles a parameter (or a radio group's choice). */
    bool reservesSecondaryClick() const override { return getClickingTogglesState(); }
};
// END JOS

class SliderItem : public GuiItem,
                  private juce::Timer   // JOS: the flying knob's 30 Hz poll (see updateLiveDisplay)
{

public:
    FOLEYS_DECLARE_GUI_FACTORY (SliderItem)

    static const juce::Identifier  pSliderType;
    static const juce::StringArray pSliderTypes;

    static const juce::Identifier  pSliderTextBox;
    static const juce::StringArray pTextBoxPositions;

    static const juce::Identifier  pValue;
    static const juce::Identifier  pDefaultValue;
    static const juce::Identifier  pMinValue;
    static const juce::Identifier  pMaxValue;
    static const juce::Identifier  pMidValue;
    static const juce::Identifier  pInterval;
    static const juce::Identifier  pSuffix;

    static const juce::Identifier  pFilmStrip;
    static const juce::Identifier  pNumImages;

    // BEGIN JOS CHANGE: THE FLYING KNOB (jos-juce-plugins M8, 2026-09-16)
    static const juce::Identifier  pLiveValue;
    static const juce::Identifier  pLiveActive;
    // END JOS CHANGE

    SliderItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "slider-background", juce::Slider::backgroundColourId },
            { "slider-thumb", juce::Slider::thumbColourId },
            { "slider-track", juce::Slider::trackColourId },
            { "rotary-fill", juce::Slider::rotarySliderFillColourId },
            { "rotary-outline", juce::Slider::rotarySliderOutlineColourId },
            { "slider-text", juce::Slider::textBoxTextColourId },
            { "slider-text-background", juce::Slider::textBoxBackgroundColourId },
            { "slider-text-highlight", juce::Slider::textBoxHighlightColourId },
            { "slider-text-outline", juce::Slider::textBoxOutlineColourId }
        });

        addAndMakeVisible (slider);
    }

    // BEGIN JOS CHANGE: stop the flying knob's poll before the slider goes.
    ~SliderItem() override { stopTimer(); }
    // END JOS CHANGE

    void update() override
    {
        attachment.reset();

        auto type = getProperty (pSliderType).toString();
        slider.setAutoOrientation (type.isEmpty() || type == pSliderTypes [0]);

        if (type == pSliderTypes [1])
            slider.setSliderStyle (juce::Slider::LinearHorizontal);
        else if (type == pSliderTypes [2])
            slider.setSliderStyle (juce::Slider::LinearVertical);
        else if (type == pSliderTypes [3])
            slider.setSliderStyle (juce::Slider::Rotary);
        else if (type == pSliderTypes [4])
            slider.setSliderStyle (juce::Slider::RotaryHorizontalVerticalDrag);
        else if (type == pSliderTypes [5])
            slider.setSliderStyle (juce::Slider::IncDecButtons);

        auto textbox = getProperty (pSliderTextBox).toString();
        if (textbox == pTextBoxPositions [0])
            slider.setTextBoxStyle (juce::Slider::NoTextBox, false, slider.getTextBoxWidth(), slider.getTextBoxHeight());
        else if (textbox == pTextBoxPositions [1])
            slider.setTextBoxStyle (juce::Slider::TextBoxAbove, false, slider.getTextBoxWidth(), slider.getTextBoxHeight());
        else if (textbox == pTextBoxPositions [3])
            slider.setTextBoxStyle (juce::Slider::TextBoxLeft, false, slider.getTextBoxWidth(), slider.getTextBoxHeight());
        else if (textbox == pTextBoxPositions [4])
            slider.setTextBoxStyle (juce::Slider::TextBoxRight, false, slider.getTextBoxWidth(), slider.getTextBoxHeight());
        else
            slider.setTextBoxStyle (juce::Slider::TextBoxBelow, false, slider.getTextBoxWidth(), slider.getTextBoxHeight());

        double minValue = getProperty (pMinValue);
        double maxValue = getProperty (pMaxValue);
        double interval = getProperty (pInterval);
        if (maxValue > minValue)
            slider.setRange (minValue, maxValue, interval);

        // BEGIN JOS CHANGE
        // mid-value="x": the value at the slider's physical midpoint, for
        // property-bound sliders (value=) that need a non-linear feel.  A
        // parameter attachment gets its skew from the NormalisableRange; a
        // property binding has no range object, so this is the only way to
        // express e.g. a log zoom.  mid-value = sqrt(min*max) gives log feel.
        double midValue = getProperty (pMidValue);
        if (midValue > minValue && midValue < maxValue)
            slider.setSkewFactorFromMidPoint (midValue);
        // END JOS CHANGE

        auto suffix = getProperty (pSuffix).toString();
        slider.setTextValueSuffix (suffix);

        auto valueID = configNode.getProperty (pValue, juce::String()).toString();
        if (valueID.isNotEmpty())
            slider.getValueObject().referTo (getMagicState().getPropertyAsValue (valueID));

        // BEGIN JOS CHANGE
        auto defaultID = configNode.getProperty (pDefaultValue, juce::String()).toString();
        if (defaultID.isNotEmpty()) {
          double defaultValue = getProperty (pDefaultValue);
          slider.setDoubleClickReturnValue(/* shouldDoubleClickBeEnabled */ true, /* valueToSetOnDoubleClick */ defaultValue);
        }
        // END JOS CHANGE

        auto paramID = getControlledParameterID ({});
        // BEGIN JOS CHANGE: a parameter this processor does not have hides the
        // whole item (one `***` line, no assert) instead of leaving a dead
        // slider parked at its range minimum.  See GuiItem::hideIfParameterMissing.
        if (paramID.isNotEmpty() && ! hideIfParameterMissing (paramID))
        // END JOS CHANGE
            attachment = getMagicState().createAttachment (paramID, slider);

        auto filmStripName = getProperty (pFilmStrip).toString();
        if (filmStripName.isNotEmpty())
        {
            auto filmStrip = Resources::getImage (filmStripName);
            slider.setFilmStrip (filmStrip);
        }

        int numFilmImages = getProperty (pNumImages);
        slider.setNumImages (numFilmImages, false);

        // BEGIN JOS CHANGE: THE FLYING KNOB (jos-juce-plugins M8, 2026-09-16).
        //
        // `live-active="<Node:property>"` and `live-value="<Node:property>"`.
        // While the ACTIVE property is true this slider stops being a control
        // and becomes a DISPLAY: its one thumb flies to the live value, the
        // textbox prints it, the thumb and track are dimmed (the palette's own
        // colours at reduced alpha -- no colour is invented here), and the
        // mouse is swallowed.  When it goes false the slider re-syncs from its
        // parameter attachment and is a normal control again.
        //
        // WHAT IT IS FOR: a per-string, per-block value that cannot be a
        // parameter -- jos-juce-plugins drives a control from MIDI pressure
        // through a (Min, Max) pair, and while that pair is on the control's
        // own knob is IGNORED by the engine.  A knob that keeps showing the
        // ignored number is a lie; this makes it show what the engine is
        // actually using.
        //
        // THE ONE TRAP: setValue() MUST be dontSendNotification.  With a
        // notification the SliderParameterAttachment hears sliderValueChanged
        // and writes the live value INTO the parameter -- which would turn a
        // display into a writer and destroy the player's own setting the first
        // time a finger moved.
        // Land on the ground state first.  update() can run again on a slider
        // that is already flying (PGM re-attaches items freely), and dimming a
        // dimmed colour a second time would compound the alpha.
        applyLiveFlying (false);
        stopTimer();
        liveValueID  = configNode.getProperty (pLiveValue,  juce::String()).toString();
        liveActiveID = configNode.getProperty (pLiveActive, juce::String()).toString();
        if (liveValueID.isNotEmpty() != liveActiveID.isNotEmpty())
        {
            // FAIL LOUD: half a binding is a slider that would silently never
            // fly, or fly to nothing.  Both attributes or neither.
            juce::Logger::writeToLog ("*** SliderItem: live-value and live-active must be given TOGETHER"
                                      " (live-value=\"" + liveValueID + "\" live-active=\"" + liveActiveID + "\")");
            liveValueID = liveActiveID = {};
        }
        else if (liveValueID.isNotEmpty())
        {
            updateLiveDisplay();
            startTimerHz (30);
        }
        // END JOS CHANGE
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;

        props.push_back ({ configNode, IDs::parameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pSliderType, SettableProperty::Choice, pSliderTypes [0], magicBuilder.createChoicesMenuLambda (pSliderTypes) });
        props.push_back ({ configNode, pSliderTextBox, SettableProperty::Choice, pTextBoxPositions [2], magicBuilder.createChoicesMenuLambda (pTextBoxPositions) });
        props.push_back ({ configNode, pValue, SettableProperty::Choice, 1.0f, magicBuilder.createPropertiesMenuLambda() });
        // BEGIN JOS CHANGE
        props.push_back ({ configNode, pDefaultValue, SettableProperty::Number, 1.0f, {} });
        // END JOS CHANGE
        props.push_back ({ configNode, pMinValue, SettableProperty::Number, 0.0f, {} });
        props.push_back ({ configNode, pMaxValue, SettableProperty::Number, 2.0f, {} });
        // BEGIN JOS CHANGE
        props.push_back ({ configNode, pMidValue, SettableProperty::Number, 0.0f, {} });
        // END JOS CHANGE
        props.push_back ({ configNode, pInterval, SettableProperty::Number, 0.0f, {} });
        props.push_back ({ configNode, pSuffix, SettableProperty::Text, {}, {} });
        props.push_back ({ configNode, pFilmStrip, SettableProperty::Choice, 0.0f, magicBuilder.createChoicesMenuLambda(Resources::getResourceFileNames()) });
        props.push_back ({ configNode, pNumImages, SettableProperty::Number, 0.0f, {} });
        // BEGIN JOS CHANGE: THE FLYING KNOB
        props.push_back ({ configNode, pLiveValue,  SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        props.push_back ({ configNode, pLiveActive, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        // END JOS CHANGE

        return props;
    }

    juce::String getControlledParameterID (juce::Point<int>) override
    {
        return configNode.getProperty (IDs::parameter, juce::String()).toString();
    }

    juce::Component* getWrappedComponent() override
    {
        return &slider;
    }

private:
    // BEGIN JOS CHANGE: THE FLYING KNOB
    /** Apply (or lift) the live display.  Called on every change of either
        bound property, and once at the end of update(). */
    void updateLiveDisplay()
    {
        if (liveActiveID.isEmpty())
            return;

        // READ FRESH, EVERY TICK, AND POLL RATHER THAN LISTEN.  This is not
        // laziness, it is the only thing that works: a juce::Value referred to
        // a property node is DETACHED the moment the host replaces the state
        // (MagicProcessorState::setStateInformation copies a whole property
        // tree over the old one, giving new child nodes), and after that the
        // listener is never called again -- the slider simply stops flying,
        // says nothing, and looks like a control that is merely ignoring you.
        // Measured, 2026-09-16: the listener form bound five times during boot
        // and fired exactly zero times afterwards.  A poll is also correct
        // across every rebuild PGM does for its own reasons (a Perform/Edit
        // swap, a tab page, the view cache), with no bookkeeping -- the same
        // argument jos::ModalBridgeGreyer records for greying its knobs.
        //
        // A VOID property reads false, which is exactly the right default:
        // "no live value has ever been published for this control".
        const bool flying = static_cast<bool> (getMagicState().getPropertyAsValue (liveActiveID).getValue());

        if (flying)
        {
            // THE ONE TRAP, again: dontSendNotification, or the attachment
            // writes this number into the parameter.
            const double v = static_cast<double> (getMagicState().getPropertyAsValue (liveValueID).getValue());
            if (v != lastLiveValue)
            {
                lastLiveValue = v;
                slider.setValue (v, juce::dontSendNotification);
            }
        }

        applyLiveFlying (flying);
    }

    void timerCallback() override { updateLiveDisplay(); }

    /** The TRANSITION, idempotent: enable/disable, dim/undim, re-sync. */
    void applyLiveFlying (bool flying)
    {
        if (flying == liveFlying)
            return;

        liveFlying = flying;

        // SWALLOW THE MOUSE.  juce::Slider::mouseDown / mouseDrag both test
        // isEnabled() first, so a disabled slider receives the click and does
        // nothing with it -- it does not fall through to whatever is behind.
        // (The same device jos::ModalBridgeGreyer uses to grey a dead knob.)
        slider.setEnabled (! flying);

        // DIM THE THUMB AND THE TRACK, in the PALETTE'S OWN COLOURS: whatever
        // findColour() resolves to right now, at reduced alpha.  Nothing here
        // invents a colour, so a theme change still owns the look.  The text
        // colours are left alone: the textbox is the number the player is
        // meant to read.
        static constexpr int dimmedIds[] = { juce::Slider::thumbColourId,
                                             juce::Slider::trackColourId,
                                             juce::Slider::rotarySliderFillColourId,
                                             juce::Slider::rotarySliderOutlineColourId };
        if (flying)
        {
            for (int i = 0; i < 4; ++i)
            {
                const int id = dimmedIds[i];
                liveHadColour[i] = slider.isColourSpecified (id);
                liveOldColour[i] = slider.findColour (id);
                slider.setColour (id, liveOldColour[i].withMultipliedAlpha (0.55f));
            }
        }
        else
        {
            for (int i = 0; i < 4; ++i)
            {
                const int id = dimmedIds[i];
                if (liveHadColour[i]) slider.setColour (id, liveOldColour[i]);
                else                  slider.removeColour (id);
            }
            // Back to the parameter's own value, from the attachment itself --
            // never from anything this class remembered, which could be stale.
            lastLiveValue = std::numeric_limits<double>::quiet_NaN();
            if (attachment != nullptr)
                attachment->sendInitialUpdate();
        }
        slider.repaint();
    }

    juce::String liveValueID, liveActiveID;   ///< empty = this slider never flies
    double       lastLiveValue = std::numeric_limits<double>::quiet_NaN();
    bool         liveFlying = false;
    bool         liveHadColour[4] { false, false, false, false };
    juce::Colour liveOldColour[4];
    // END JOS CHANGE

    AutoOrientationSlider slider;
    std::unique_ptr<juce::SliderParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (SliderItem)
};
const juce::Identifier  SliderItem::pSliderType   { "slider-type" };
const juce::StringArray SliderItem::pSliderTypes  { "auto", "linear-horizontal", "linear-vertical", "rotary", "rotary-horizontal-vertical", "inc-dec-buttons" };
const juce::Identifier  SliderItem::pSliderTextBox    { "slider-textbox" };
const juce::StringArray SliderItem::pTextBoxPositions { "no-textbox", "textbox-above", "textbox-below", "textbox-left", "textbox-right" };
const juce::Identifier  SliderItem::pValue      { "value" };
const juce::Identifier  SliderItem::pMinValue   { "min-value" };
const juce::Identifier  SliderItem::pMaxValue   { "max-value" };
// BEGIN JOS CHANGE
const juce::Identifier  SliderItem::pMidValue   { "mid-value" };
// END JOS CHANGE
// BEGIN JOS CHANGE
const juce::Identifier  SliderItem::pDefaultValue { "default" };
// END JOS CHANGE
const juce::Identifier  SliderItem::pInterval   { "interval" };
const juce::Identifier  SliderItem::pSuffix     { "suffix" };
const juce::Identifier  SliderItem::pFilmStrip  { "filmstrip" };
const juce::Identifier  SliderItem::pNumImages  { "num-filmstrip-images" };
// BEGIN JOS CHANGE: THE FLYING KNOB
const juce::Identifier  SliderItem::pLiveValue  { "live-value" };
const juce::Identifier  SliderItem::pLiveActive { "live-active" };
// END JOS CHANGE


//==============================================================================

class ComboBoxItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (ComboBoxItem)

    static const juce::Identifier pProperty;
    static const juce::Identifier pChoices;

    ComboBoxItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "combo-background", juce::ComboBox::backgroundColourId },
            { "combo-text", juce::ComboBox::textColourId },
            { "combo-outline", juce::ComboBox::outlineColourId },
            { "combo-button", juce::ComboBox::buttonColourId },
            { "combo-arrow", juce::ComboBox::arrowColourId },
            { "combo-focused-outline", juce::ComboBox::focusedOutlineColourId },
            { "combo-menu-background", juce::PopupMenu::backgroundColourId },
            { "combo-menu-background-highlight", juce::PopupMenu::highlightedBackgroundColourId },
            { "combo-menu-text", juce::PopupMenu::textColourId },
            { "combo-menu-text-highlight", juce::PopupMenu::highlightedTextColourId }
        });

        addAndMakeVisible (comboBox);
    }

    ~ComboBoxItem() override
    {
        property.removeListener (&propertyListener);
    }

    // JOS: dual parameter/property binding, exactly parallel to
    // ToggleButtonItem.  parameter="..." is patch content (automatable, saved
    // in presets) and is unchanged; property="..." is view state, stored in
    // MagicGUIState's property tree as the selected item's TEXT (choice lists
    // persist by NAME, not index -- a list may grow or reorder between
    // sessions).  The property path never reaches the APVTS, so a
    // property-bound choice stays out of presets and the automation list.
    void update() override
    {
        attachment.reset();
        property.removeListener (&propertyListener);
        comboBox.onChange = nullptr;

        const auto paramID    = configNode.getProperty (IDs::parameter, juce::String()).toString();
        const auto propertyID = getProperty (pProperty).toString();

        if (paramID.isNotEmpty() && propertyID.isNotEmpty())
        {
            // Both bindings on one ComboBox is a layout error: they would
            // fight over the selection.  Say so and let the parameter win.
            std::cerr << "*** foleys_MagicJUCEFactories.cpp: ComboBox has BOTH parameter=\""
                      << paramID << "\" and property=\"" << propertyID
                      << "\" -- using the parameter and IGNORING the property.\n";
            jassertfalse;
        }

        if (paramID.isNotEmpty())
        {
            if (auto* parameter = getMagicState().getParameter (paramID))
            {
                comboBox.clear();
                comboBox.addItemList (parameter->getAllValueStrings(), 1);
                attachment = getMagicState().createAttachment (paramID, comboBox);
            }
            // BEGIN JOS CHANGE: ...and otherwise HIDE, with one `***` line and
            // no assert.  A ComboBox was the worst of the three: no parameter
            // meant no addItemList either, so it drew an EMPTY menu.
            else
            {
                hideIfParameterMissing (paramID);
            }
            // END JOS CHANGE
            return;
        }

        if (propertyID.isEmpty())
            return;

        // Choice list: the choices="A,B,C" layout attribute when present,
        // otherwise a StringArray provider registered on MagicGUIState under
        // the property path (for lists only code knows, e.g. a per-instrument
        // string list).
        juce::StringArray items;
        const auto choicesAttr = getProperty (pChoices).toString();
        if (choicesAttr.isNotEmpty())
            items = juce::StringArray::fromTokens (choicesAttr, ",", "");
        else
            items = getMagicState().getChoicesFor (propertyID);
        items.trim();
        items.removeEmptyStrings();

        if (items.isEmpty())
        {
            // An empty menu is a dead control with no complaint anywhere --
            // the same invisible failure mode as TextButton's unregistered
            // onClick.  Say so.
            std::cerr << "*** foleys_MagicJUCEFactories.cpp: ComboBox property=\""
                      << propertyID << "\" has no choices=\"...\" attribute and no "
                         "setChoicesProvider() registration -- its menu will be EMPTY.\n";
        }

        comboBox.clear();
        comboBox.addItemList (items, 1);

        property.referTo (getMagicState().getPropertyAsValue (propertyID));
        property.addListener (&propertyListener);
        propertyChanged (property); // seed the selection from the current value

        comboBox.onChange = [this]
        {
            if (comboBox.getSelectedId() > 0)
                property.setValue (comboBox.getText());
        };
    }

    // The property (text) changed -- from this box, a relaunch restore, or
    // another control bound to the same path.  Select the item of that name;
    // an unknown or unset name shows NO selection rather than silently
    // substituting another item.  (A nested listener, NOT an override of
    // GuiItem::valueChanged -- the base class is already a Value::Listener
    // for its visibility binding.)
    void propertyChanged (juce::Value& source)
    {
        const auto text = source.getValue().toString();
        for (int i = 0; i < comboBox.getNumItems(); ++i)
        {
            if (comboBox.getItemText (i) == text)
            {
                comboBox.setSelectedItemIndex (i, juce::dontSendNotification);
                return;
            }
        }
        comboBox.setSelectedId (0, juce::dontSendNotification);
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, IDs::parameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pProperty, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        props.push_back ({ configNode, pChoices, SettableProperty::Text, {}, {} });
        return props;
    }

    // JOS: expose the bound parameter so the self-teaching GUI can serve this
    // ComboBox a tooltip + long-press/right-click help (mirrors SliderItem).
    juce::String getControlledParameterID (juce::Point<int>) override
    {
        return configNode.getProperty (IDs::parameter, juce::String()).toString();
    }

    juce::Component* getWrappedComponent() override
    {
        return &comboBox;
    }

private:
    struct PropertyListener : juce::Value::Listener
    {
        explicit PropertyListener (ComboBoxItem& o) : owner (o) {}
        void valueChanged (juce::Value& source) override { owner.propertyChanged (source); }
        ComboBoxItem& owner;
    };

    HelpableComboBox comboBox;
    std::unique_ptr<juce::ComboBoxParameterAttachment> attachment;
    juce::Value property;
    PropertyListener propertyListener { *this };

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ComboBoxItem)
};
const juce::Identifier ComboBoxItem::pProperty { "property" };
const juce::Identifier ComboBoxItem::pChoices  { "choices" };

//==============================================================================

class TextButtonItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (TextButtonItem)

    static const juce::Identifier pText;
    static const juce::Identifier pProperty;
    static const juce::Identifier pOnClick;

    TextButtonItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "button-color", juce::TextButton::buttonColourId },
            { "button-on-color", juce::TextButton::buttonOnColourId },
            { "button-off-text", juce::TextButton::textColourOffId },
            { "button-on-text", juce::TextButton::textColourOnId }
        });

        addAndMakeVisible (button);
    }

    void update() override
    {
        auto parameterName = configNode.getProperty (IDs::parameter, juce::String()).toString();
        auto radioValue    = getProperty (IDs::buttonRadioValue);
        auto propertyName  = getProperty (pProperty).toString();

        // BEGIN JOS CHANGE: outside the changed-parameter guard on purpose - the
        // hide has to be re-asserted on every update(), while the attachment must
        // NOT be rebuilt on every update().  A radio button (radio-value set)
        // never attaches, so it is not judged here.
        const bool parameterMissing = radioValue.isVoid() && hideIfParameterMissing (parameterName);
        // END JOS CHANGE

        // Only recreate the attachment if the parameter changed (same fix as ToggleButtonItem).
        if (parameterName != currentParameterName)
        {
            attachment.reset();
            currentParameterName = parameterName;

            if (parameterName.isNotEmpty() && radioValue.isVoid() && ! parameterMissing)
                attachment = getMagicState().createAttachment (parameterName, button);
        }

        if (propertyName.isNotEmpty())
            property.referTo (getMagicState().getPropertyAsValue (propertyName));

        auto groupID = static_cast<int>(getProperty (IDs::buttonRadioGroup));
        if (groupID > 0)
        {
            button.setRadioGroupId (groupID);

#if JOS_ALLOW_RADIO_BUTTONS == 1 // JOS temp workaround
            // BEGIN JOS (from Nick, shared/JUCE 79b1889544): radio semantics
            // only for a button that DECLARES a radio value.  With a void
            // radioValue the handler compared the parameter against 0 and
            // overwrote the toggle state the ButtonParameterAttachment had
            // just set (a plain parameter-bound button in a radio group drew
            // the wrong state until the parameter next changed).
            if (! radioValue.isVoid())
                handler.setRadioGroupValue(radioValue, getMagicState().getParameter(parameterName));
            // END JOS
#endif
        }

        button.setClickingTogglesState (parameterName.isNotEmpty() || groupID > 0);
        button.setButtonText (magicBuilder.getStyleProperty (pText, configNode));

        auto triggerID = getProperty (pOnClick).toString();
        triggerToCall = triggerID.isNotEmpty() ? getMagicState().getTrigger (triggerID) : nullptr;

        // A NAMED TRIGGER THAT NOBODY REGISTERED IS A SILENTLY DEAD BUTTON.
        // getTrigger() returns nullptr for a name it does not know, and
        // assigning that to button.onClick below leaves a control that draws,
        // highlights on hover and depresses on click while doing nothing at
        // all -- with no complaint at build time or run time.  That is the one
        // failure mode this widget has, and it is invisible, so say so.
        //
        // Silent while the PGM editor is open, where a not-yet-chosen onClick is
        // an ordinary intermediate state.
        //
        // isEditModeOn() only EXISTS under FOLEYS_SHOW_GUI_EDITOR_PALLETTE (it is
        // declared inside that #if in foleys_MagicGUIBuilder.h), so calling it
        // unguarded broke every editor-less build -- headless JOSGLib among them.
        // Without the editor there is no intermediate state to be quiet about, so
        // the report is always due.
#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
        const bool editorIsOpen = magicBuilder.isEditModeOn();
#else
        const bool editorIsOpen = false;
#endif

        if (triggerID.isNotEmpty() && triggerToCall == nullptr && ! editorIsOpen)
        {
            // Once per button+trigger per PROCESS, not per instance.  update()
            // re-runs on every style refresh, and the whole GUI tree is rebuilt
            // several times during startup with fresh GuiItems each time -- a
            // per-instance flag reported the same dead button four times before
            // this was measured.
            static std::set<juce::String> alreadyReported;

            if (alreadyReported.insert (button.getButtonText() + "/" + triggerID).second)
            {
                std::cerr << "*** foleys_MagicJUCEFactories.cpp: TextButton \""
                          << button.getButtonText() << "\" has onClick=\"" << triggerID
                          << "\", which no addTrigger() ever registered -- this button "
                             "will do NOTHING when pressed.  Register it with "
                             "magicState.addTrigger (\"" << triggerID
                          << "\", ...) or remove the button from the layout.\n";
                // Debug stops here; release keeps the host alive and stays loud.
                jassertfalse;
            }
        }

        if (propertyName.isNotEmpty())
        {
            button.onClick = [this, radioValue]
            {
                property.setValue (radioValue);

                if (triggerToCall)
                    triggerToCall();
            };
        }
        else
        {
            button.onClick = triggerToCall;
        }
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;

        props.push_back ({ configNode, IDs::parameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pText, SettableProperty::Text, {}, {} });
        props.push_back ({ configNode, pProperty, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        props.push_back ({ configNode, pOnClick, SettableProperty::Choice, {}, magicBuilder.createTriggerMenuLambda() });
        props.push_back ({ configNode, IDs::buttonRadioGroup, SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, IDs::buttonRadioValue, SettableProperty::Number, {}, {} });

        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &button;
    }

private:
    HelpableTextButton button;   // JOS: a right-click on a parameter's button is help only
#if JOS_ALLOW_RADIO_BUTTONS == 1 // JOS temp workaround
    RadioButtonHandler handler {button, magicBuilder.getRadioButtonManager()};
#endif
    std::unique_ptr<juce::ButtonParameterAttachment> attachment;
    juce::String currentParameterName;
    std::function<void()> triggerToCall;
    juce::Value property;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextButtonItem)
};
const juce::Identifier TextButtonItem::pText     { "text" };
const juce::Identifier TextButtonItem::pOnClick  { "onClick" };
const juce::Identifier TextButtonItem::pProperty { "property" };


//==============================================================================

class ToggleButtonItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (ToggleButtonItem)

    static const juce::Identifier pText;
    static const juce::Identifier pProperty;

    ToggleButtonItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "toggle-text", juce::ToggleButton::textColourId },
            { "toggle-tick", juce::ToggleButton::tickColourId },
            { "toggle-tick-disabled", juce::ToggleButton::tickDisabledColourId }
        });

        addAndMakeVisible (button);
    }

    void update() override
    {
        auto parameterName = configNode.getProperty (IDs::parameter, juce::String()).toString();
        auto radioValue = getProperty (IDs::buttonRadioValue);

        // BEGIN JOS CHANGE: see TextButtonItem::update - the hide is re-asserted
        // every update(), the attachment is not.
        const bool parameterMissing = radioValue.isVoid() && hideIfParameterMissing (parameterName);
        // END JOS CHANGE

        // Only recreate the attachment if the parameter changed.
        // Destroying a ButtonParameterAttachment mid-gesture leaves the parameter
        // with isPerformingGesture=true (JUCE doesn't end the gesture in the destructor),
        // causing jassert failures on subsequent clicks.
        if (parameterName != currentParameterName)
        {
            attachment.reset();
            currentParameterName = parameterName;

            if (parameterName.isNotEmpty() && radioValue.isVoid() && ! parameterMissing)
                attachment = getMagicState().createAttachment (parameterName, button);
        }

        button.setButtonText (magicBuilder.getStyleProperty (pText, configNode));

        auto propertyID = getProperty (pProperty).toString();
        if (propertyID.isNotEmpty())
            button.getToggleStateValue().referTo (getMagicState().getPropertyAsValue (propertyID));

        auto groupID = static_cast<int>(getProperty (IDs::buttonRadioGroup));
        if (groupID > 0)
        {
            button.setRadioGroupId (groupID);
            button.setClickingTogglesState (true);

#if JOS_ALLOW_RADIO_BUTTONS == 1 // JOS temp workaround
            // JOS (from Nick, shared/JUCE 79b1889544): same guard as
            // TextButtonItem - a void radioValue is a plain toggle.
            if (! radioValue.isVoid())
                handler.setRadioGroupValue(radioValue, getMagicState().getParameter(parameterName));
#endif
        }
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, pText, SettableProperty::Text, {}, {} });
        props.push_back ({ configNode, IDs::parameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pProperty, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        props.push_back ({ configNode, IDs::buttonRadioGroup, SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, IDs::buttonRadioValue, SettableProperty::Number, {}, {} });
        return props;
    }

    // JOS: expose the bound parameter so the self-teaching GUI can serve this
    // ToggleButton a tooltip + long-press/right-click help (mirrors SliderItem).
    // Radio-group members carry a buttonRadioValue instead of a live attachment,
    // but they still map to the parameter, so document them the same way.
    juce::String getControlledParameterID (juce::Point<int>) override
    {
        return configNode.getProperty (IDs::parameter, juce::String()).toString();
    }

    juce::Component* getWrappedComponent() override
    {
        return &button;
    }

private:
    HelpableToggleButton button;
#if JOS_ALLOW_RADIO_BUTTONS == 1 // JOS temp workaround
    RadioButtonHandler handler {button, magicBuilder.getRadioButtonManager()};
#endif
    std::unique_ptr<juce::ButtonParameterAttachment> attachment;
    juce::String currentParameterName;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToggleButtonItem)
};
const juce::Identifier ToggleButtonItem::pText     { "text" };
const juce::Identifier ToggleButtonItem::pProperty { "property" };


//==============================================================================

class LabelItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (LabelItem)

    static const juce::Identifier  pText;
    static const juce::Identifier  pJustification;
    static const juce::Identifier  pFontSize;
    static const juce::Identifier  pEditable;
    static const juce::Identifier  pValue;

    LabelItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "label-background",         juce::Label::backgroundColourId },
            { "label-outline",            juce::Label::outlineColourId },
            { "label-text",               juce::Label::textColourId },
            { "label-editing-background", juce::Label::backgroundWhenEditingColourId },
            { "label-editing-outline",    juce::Label::outlineWhenEditingColourId },
            { "label-editing-text",       juce::Label::textWhenEditingColourId }
        });

        addAndMakeVisible (label);
    }

    void update() override
    {
        // JOS convenience expansion:
        juce::String labelText = magicBuilder.getStyleProperty (pText, configNode);
        label.setText (labelText, juce::dontSendNotification);

        auto justifications = makeJustificationsChoices();
        auto justification = getProperty (pJustification).toString();
        if (justification.isNotEmpty())
            label.setJustificationType (juce::Justification (justifications.getWithDefault (justification, juce::Justification::centredLeft)));
        else
            label.setJustificationType (juce::Justification::centredLeft);

        label.setFont (juce::FontOptions().withHeight (getProperty (pFontSize)));

        label.setEditable (getProperty (pEditable));

        auto parameterName = getProperty (IDs::parameter).toString();
        if (parameterName.isNotEmpty())
        {
            auto* parameter = getMagicState().getParameter (parameterName);
            if (parameter)
            {
                label.setEditable (true);
                attachment = std::make_unique<juce::ParameterAttachment>(
                    *parameter,
                    [&, parameter](float value)
                    {
                        auto normalised = parameter->convertTo0to1 (value);
                        label.setText (parameter->getText (normalised, 0),
                                       juce::dontSendNotification);
                    });
                label.onTextChange = [&, parameter]
                {
                    auto denormalised = parameter->convertFrom0to1 (parameter->getValueForText (label.getText()));
                    attachment->setValueAsCompleteGesture (denormalised);
                };
                attachment->sendInitialUpdate();
            }
        }

        auto propertyPath = getProperty (pValue).toString();
        if (propertyPath.isNotEmpty())
            label.getTextValue().referTo (getMagicState().getPropertyAsValue (propertyPath));
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, pText, SettableProperty::Text, {}, {} });
        props.push_back ({ configNode, pJustification, SettableProperty::Choice, {}, magicBuilder.createChoicesMenuLambda (getAllKeyNames (makeJustificationsChoices())) });
        props.push_back ({ configNode, pFontSize, SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pEditable, SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, IDs::parameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pValue, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &label;
    }

private:
    juce::Label                                label;
    std::unique_ptr<juce::ParameterAttachment> attachment;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LabelItem)
};
const juce::Identifier  LabelItem::pText            { "text" };
const juce::Identifier  LabelItem::pJustification   { "justification" };
const juce::Identifier  LabelItem::pFontSize        { "font-size" };
const juce::Identifier  LabelItem::pEditable        { "editable" };
const juce::Identifier  LabelItem::pValue           { "value" };

//==============================================================================

class TextEditorItem : public GuiItem
{
public:
  FOLEYS_DECLARE_GUI_FACTORY (TextEditorItem)

  static const juce::Identifier  pText;
  static const juce::Identifier  pJustification;
  static const juce::Identifier  pFontSize;
  static const juce::Identifier  pReadOnly;
  static const juce::Identifier  pValue;

  TextEditorItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
  {
    setColourTranslation (
                          {
                            // Following https://docs.juce.com/master/classTextEditor.html#aa805220923c93cd808a92fff0e3fb71daf840969fe4a492f0e5fbe30f5948c8ca
                            { "textEditor-background",         juce::TextEditor::backgroundColourId },
                              { "textEditor-text",               juce::TextEditor::textColourId },
                                { "textEditor-highlight",          juce::TextEditor::highlightColourId },
                                  { "textEditor-highlightedText",    juce::TextEditor::highlightedTextColourId },
                                    { "textEditor-outline",            juce::TextEditor::outlineColourId },
                                      { "textEditor-focusedOutline",     juce::TextEditor::focusedOutlineColourId },
                                        { "textEditor-shadow",             juce::TextEditor::shadowColourId }
                          });

    addAndMakeVisible (textEditor);
  }

  void update() override
  {
    textEditor.setMultiLine (/* shouldBeMultiLine */ true, /* shouldWordWrap */ true); // otherwise use a label!

    juce::String text = magicBuilder.getStyleProperty (pText, configNode);
    textEditor.setText (text, juce::dontSendNotification);
    textEditor.setReturnKeyStartsNewLine(/* shouldStartNewLine */ true);
    auto justifications = makeJustificationsChoices();
    auto justification = getProperty (pJustification).toString();
    if (justification.isNotEmpty())
      textEditor.setJustification (juce::Justification (justifications.getWithDefault (justification, juce::Justification::centredLeft)));
    else
      textEditor.setJustification (juce::Justification::centredLeft);

    textEditor.setFont (juce::Font (getProperty (pFontSize)));

    textEditor.setReadOnly (getProperty (pReadOnly));

    auto propertyPath = getProperty (pValue).toString();
    if (propertyPath.isNotEmpty())
      textEditor.getTextValue().referTo (getMagicState().getPropertyAsValue (propertyPath));
  }

  std::vector<SettableProperty> getSettableProperties() override
  {
    std::vector<SettableProperty> props;
    props.push_back ({ configNode, pText, SettableProperty::Text, {}, {} });
    props.push_back ({ configNode, pJustification, SettableProperty::Choice, {}, magicBuilder.createChoicesMenuLambda (getAllKeyNames (makeJustificationsChoices())) });
    props.push_back ({ configNode, pFontSize, SettableProperty::Number, {}, {} });
    props.push_back ({ configNode, pReadOnly, SettableProperty::Toggle, {}, {} });
    props.push_back ({ configNode, pValue, SettableProperty::Choice, {}, magicBuilder.createPropertiesMenuLambda() });
    return props;
  }

  juce::Component* getWrappedComponent() override
  {
    return &textEditor;
  }

private:
  juce::TextEditor textEditor;
  std::unique_ptr<juce::ParameterAttachment> attachment;

  JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (TextEditorItem)
};
const juce::Identifier  TextEditorItem::pText            { "text" };
const juce::Identifier  TextEditorItem::pJustification   { "justification" };
const juce::Identifier  TextEditorItem::pFontSize        { "font-size" };
const juce::Identifier  TextEditorItem::pReadOnly        { "read-only" };
const juce::Identifier  TextEditorItem::pValue           { "value" };

//==============================================================================

class PlotItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (PlotItem)

    static const juce::Identifier  pDecay;
    static const juce::Identifier  pGradient;

    PlotItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "plot-color", MagicPlotComponent::plotColourId },
            { "plot-fill-color", MagicPlotComponent::plotFillColourId },
            { "plot-inactive-color", MagicPlotComponent::plotInactiveColourId },
            { "plot-inactive-fill-color", MagicPlotComponent::plotInactiveFillColourId }
        });

        addAndMakeVisible (plot);
    }

    void update() override
    {
        auto sourceID = configNode.getProperty (IDs::source, juce::String()).toString();
        if (sourceID.isNotEmpty())
            plot.setPlotSource (getMagicState().getObjectWithType<MagicPlotSource>(sourceID));

        auto decay = float (getProperty (pDecay));
        plot.setDecayFactor (decay);

        auto gradient = configNode.getProperty (pGradient, juce::String()).toString();
        plot.setGradientFromString (gradient, magicBuilder.getStylesheet());
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, IDs::source, SettableProperty::Choice, {}, magicBuilder.createObjectsMenuLambda<MagicPlotSource>() });
        props.push_back ({ configNode, pDecay,      SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pGradient,   SettableProperty::Gradient, {}, {} });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &plot;
    }

private:
    MagicPlotComponent plot;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (PlotItem)
};
const juce::Identifier  PlotItem::pDecay    {"plot-decay"};
const juce::Identifier  PlotItem::pGradient {"plot-gradient"};

//==============================================================================

class AudioPlotItem : public GuiItem //? : public PlotItem
{
public:

    FOLEYS_DECLARE_GUI_FACTORY (AudioPlotItem)

    static const juce::Identifier  pDecay;
    static const juce::Identifier  pGradient;

    static const juce::Identifier  pTriggeredPos;
    static const juce::Identifier  pTriggeredNeg;
    static const juce::Identifier  pOverlay;
    static const juce::Identifier  pNormalize;
    static const juce::Identifier  pLatch;
    // (`plot-channel` was removed 2026-07-24: the FIRST channel to plot is the
    //  pusher's business -- pushSamples(buffer, firstChannel, numChannels, len)
    //  already slices it -- and having a second, GUI-side selector for the same
    //  thing was a standing source of confusion.  In jos-juce-plugins the
    //  per-string selection it was reached for is now the APVTS parameter
    //  `StringDisplay:stringToPlot`.  `plot-num-channels` stays: how many
    //  channels to overlay is genuinely a look-and-feel choice.)
    static const juce::Identifier  pNumChannels;
    static const juce::Identifier  pPlotLength;
    static const juce::Identifier  pPlotOffset;

    AudioPlotItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node) //? PlotItem (builder, node) { }
    {
        setColourTranslation (
        {
            { "plot-color", MagicAudioPlotComponent::plotColourId },
            { "plot-fill-color", MagicAudioPlotComponent::plotFillColourId },
            { "plot-inactive-color", MagicAudioPlotComponent::plotInactiveColourId },
            { "plot-inactive-fill-color", MagicAudioPlotComponent::plotInactiveFillColourId }
        });

        addAndMakeVisible (plot);
    }

    void update() override // and REPLACE, since plotSource must be our specific derived class MagicAudioPlotSource
    {
        auto sourceID = configNode.getProperty (IDs::source, juce::String()).toString();
        if (sourceID.isNotEmpty())
            plot.setPlotSource (getMagicState().getObjectWithType<MagicAudioPlotSource>(sourceID));

        auto decay = float (getProperty (pDecay));
        plot.setDecayFactor (decay);

        auto gradient = configNode.getProperty (pGradient, juce::String()).toString();
        plot.setGradientFromString (gradient, magicBuilder.getStylesheet());

        auto triggeredPos = bool (getProperty (pTriggeredPos));
        plot.setTriggeredPos (triggeredPos);

        auto triggeredNeg = bool (getProperty (pTriggeredNeg));
        plot.setTriggeredNeg (triggeredNeg);

        auto overlay = bool (getProperty (pOverlay));
        plot.setOverlay (overlay);

        auto normalize = bool (getProperty (pNormalize));
        plot.setNormalize (normalize);

        auto latch = bool (getProperty (pLatch));
        plot.setLatch (latch);

        auto numChannels = int (getProperty (pNumChannels));
        plot.setNumChannels (numChannels);

        auto plotLength = int (getProperty (pPlotLength));
        plot.setPlotLength (plotLength);

        auto plotOffset = float (getProperty (pPlotOffset));
        plot.setPlotOffset (plotOffset);
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props; //? { AudioPlotItem::getSettableProperties() };
        props.push_back ({ configNode, IDs::source, SettableProperty::Choice, {}, magicBuilder.createObjectsMenuLambda<MagicAudioPlotSource>() });
        props.push_back ({ configNode, pDecay,         SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pGradient,      SettableProperty::Gradient, {}, {} });
        props.push_back ({ configNode, pTriggeredPos,     SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, pTriggeredNeg,     SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, pOverlay,       SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, pNormalize,     SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, pLatch,         SettableProperty::Toggle, {}, {} });
        props.push_back ({ configNode, pNumChannels,   SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pPlotLength,    SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pPlotOffset,    SettableProperty::Number, {}, {} });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &plot;
    }

private:
    MagicAudioPlotComponent plot;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (AudioPlotItem)
};
const juce::Identifier  AudioPlotItem::pDecay {"plot-decay"};
const juce::Identifier  AudioPlotItem::pGradient {"plot-gradient"};
const juce::Identifier  AudioPlotItem::pTriggeredPos {"plot-triggered-pos"};
const juce::Identifier  AudioPlotItem::pTriggeredNeg {"plot-triggered-neg"};
const juce::Identifier  AudioPlotItem::pOverlay {"plot-overlay"};
const juce::Identifier  AudioPlotItem::pNormalize {"plot-normalize"};
const juce::Identifier  AudioPlotItem::pLatch {"plot-latch"};
const juce::Identifier  AudioPlotItem::pNumChannels {"plot-num-channels"};
const juce::Identifier  AudioPlotItem::pPlotLength {"plot-length"};
const juce::Identifier  AudioPlotItem::pPlotOffset {"plot-offset"};

//==============================================================================

class XYDraggerItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (XYDraggerItem)

    static const juce::Identifier  pCrosshair;
    static const juce::StringArray pCrosshairTypes;
    static const juce::Identifier  pRadius;
    static const juce::Identifier  pWheelParameter;
    static const juce::Identifier  pContextParameter;
    static const juce::Identifier  pSenseFactor;
    static const juce::Identifier  pJumpToClick;

    XYDraggerItem (MagicGUIBuilder& builder, const juce::ValueTree& node)
      : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "xy-drag-handle",      XYDragComponent::xyDotColourId },
            { "xy-drag-handle-over", XYDragComponent::xyDotOverColourId },
            { "xy-horizontal",       XYDragComponent::xyHorizontalColourId },
            { "xy-horizontal-over",  XYDragComponent::xyHorizontalOverColourId },
            { "xy-vertical",         XYDragComponent::xyVerticalColourId },
            { "xy-vertical-over",    XYDragComponent::xyVerticalOverColourId }
        });

        addAndMakeVisible (dragger);
    }

    void update() override
    {
        auto xParamID = configNode.getProperty (IDs::parameterX, juce::String()).toString();
        if (xParamID.isNotEmpty())
            dragger.setParameterX (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (xParamID)));
        else
            dragger.setParameterX (nullptr);

        auto yParamID = configNode.getProperty (IDs::parameterY, juce::String()).toString();
        if (yParamID.isNotEmpty())
            dragger.setParameterY (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (yParamID)));
        else
            dragger.setParameterY (nullptr);

        auto rightParamID = configNode.getProperty (pContextParameter, juce::String()).toString();
        if (rightParamID.isNotEmpty())
            dragger.setRightClickParameter (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (rightParamID)));

        auto wheelParamID = configNode.getProperty (pWheelParameter, juce::String()).toString();
        if (wheelParamID.isNotEmpty())
            dragger.setWheelParameter (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (wheelParamID)));

        auto crosshair = getProperty (pCrosshair);
        if (crosshair == pCrosshairTypes [0])
            dragger.setCrossHair (false, false);
        else if (crosshair == pCrosshairTypes [1])
            dragger.setCrossHair (true, false);
        else if (crosshair == pCrosshairTypes [2])
            dragger.setCrossHair (false, true);
        else
            dragger.setCrossHair (true, true);

        auto radius = getProperty (pRadius);
        if (! radius.isVoid())
            dragger.setRadius (radius);

        auto factor = getProperty (pSenseFactor);
        if (! factor.isVoid())
            dragger.setSenseFactor (factor);

        auto jumpToClick = getProperty (pJumpToClick);
        if (! jumpToClick.isVoid())
            dragger.setJumpToClick (jumpToClick);
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;

        props.push_back ({ configNode, IDs::parameterX, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, IDs::parameterY, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pContextParameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pWheelParameter, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pCrosshair, SettableProperty::Choice, {}, magicBuilder.createChoicesMenuLambda (pCrosshairTypes) });
        props.push_back ({ configNode, pRadius, SettableProperty::Number, {}, {}});
        props.push_back ({ configNode, pSenseFactor, SettableProperty::Number, {}, {}});
        props.push_back ({ configNode, pJumpToClick, SettableProperty::Toggle, {}, {}});

        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &dragger;
    }

private:
    XYDragComponent dragger;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XYDraggerItem)
};
const juce::Identifier  XYDraggerItem::pCrosshair       { "xy-crosshair" };
const juce::StringArray XYDraggerItem::pCrosshairTypes  { "no-crosshair", "vertical", "horizontal", "crosshair" };
const juce::Identifier  XYDraggerItem::pRadius          { "xy-radius" };
const juce::Identifier  XYDraggerItem::pWheelParameter  { "wheel-parameter" };
const juce::Identifier  XYDraggerItem::pContextParameter { "right-click" };
const juce::Identifier  XYDraggerItem::pSenseFactor     { "xy-sense-factor" };
const juce::Identifier  XYDraggerItem::pJumpToClick     { "xy-jump-to-click" };

//==============================================================================

class XYDraggerItemJOS : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (XYDraggerItemJOS)

    static const juce::Identifier  pCrosshair;
    static const juce::StringArray pCrosshairTypes;
    static const juce::Identifier  pDotType;
    static const juce::StringArray pDotTypes;
    static const juce::Identifier  pRadius;
    static const juce::Identifier  pLineThickness;
    static const juce::Identifier  pSenseFactor;
    static const juce::Identifier  pJumpToClick;

    XYDraggerItemJOS (MagicGUIBuilder& builder, const juce::ValueTree& node)
      : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "xy-drag-handle",      XYDragComponent::xyDotColourId },
            { "xy-drag-handle-over", XYDragComponent::xyDotOverColourId },
            { "xy-horizontal",       XYDragComponent::xyHorizontalColourId },
            { "xy-horizontal-over",  XYDragComponent::xyHorizontalOverColourId },
            { "xy-vertical",         XYDragComponent::xyVerticalColourId },
            { "xy-vertical-over",    XYDragComponent::xyVerticalOverColourId }
        });

        addAndMakeVisible (draggerJOS);
    }

    void update() override
    {
        auto xParamID = configNode.getProperty (IDs::parameterX, juce::String()).toString();
        if (xParamID.isNotEmpty())
            draggerJOS.setParameterX (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (xParamID)));
        else
            draggerJOS.setParameterX (nullptr);

        auto yParamID = configNode.getProperty (IDs::parameterY, juce::String()).toString();
        if (yParamID.isNotEmpty())
            draggerJOS.setParameterY (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (yParamID)));
        else
            draggerJOS.setParameterY (nullptr);


        auto rightParamID = configNode.getProperty ("right-click", juce::String()).toString();
        if (rightParamID.isNotEmpty())
            draggerJOS.setRightClickParameter (dynamic_cast<juce::RangedAudioParameter*>(getMagicState().getParameter (rightParamID)));

        auto crosshair = getProperty (pCrosshair);
        if (crosshair == pCrosshairTypes [0])
            draggerJOS.setCrossHair (false, false);
        else if (crosshair == pCrosshairTypes [1])
            draggerJOS.setCrossHair (true, false);
        else if (crosshair == pCrosshairTypes [2])
            draggerJOS.setCrossHair (false, true);
        else
            draggerJOS.setCrossHair (true, true);

        juce::String dotType = getProperty (pDotType);
        bool matched = false;
        for (int i=0; i<4; i++)
        {
            if (dotType == pDotTypes [i])
            {
                draggerJOS.setDotType ((DOT_TYPE)i);
                matched = true;
                break;
            }
        }
        if (! matched)
        {
            draggerJOS.setDotType (DOT_TYPE_ZERO); // default
        }

        auto radius = getProperty (pRadius);
        if (! radius.isVoid())
            draggerJOS.setRadius (radius);

        auto lineThickness = getProperty (pLineThickness);
        if (! lineThickness.isVoid())
            draggerJOS.setLineThickness (lineThickness);

        auto factor = getProperty (pSenseFactor);
        if (! factor.isVoid())
            draggerJOS.setSenseFactor (factor);

        auto jumpToClick = getProperty (pJumpToClick);
        if (! jumpToClick.isVoid())
            draggerJOS.setJumpToClick (jumpToClick);
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;

        props.push_back ({ configNode, IDs::parameterX, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, IDs::parameterY, SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, "right-click", SettableProperty::Choice, {}, magicBuilder.createParameterMenuLambda() });
        props.push_back ({ configNode, pCrosshair, SettableProperty::Choice, {}, magicBuilder.createChoicesMenuLambda (pCrosshairTypes) });
        props.push_back ({ configNode, pDotType, SettableProperty::Choice, {}, magicBuilder.createChoicesMenuLambda (pDotTypes) });
        props.push_back ({ configNode, pRadius, SettableProperty::Number, {}, {}});
        props.push_back ({ configNode, pLineThickness, SettableProperty::Number, {}, {}});
        props.push_back ({ configNode, pSenseFactor, SettableProperty::Number, {}, {}});
        props.push_back ({ configNode, pJumpToClick, SettableProperty::Toggle, {}, {}});

        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &draggerJOS;
    }

private:
    XYDragComponentJOS draggerJOS;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (XYDraggerItemJOS)
};
const juce::Identifier  XYDraggerItemJOS::pCrosshair       { "xy-crosshair" };
const juce::StringArray XYDraggerItemJOS::pCrosshairTypes  { "no-crosshair", "vertical", "horizontal", "crosshair" };
const juce::Identifier  XYDraggerItemJOS::pDotType         { "xy-zero" };
const juce::StringArray XYDraggerItemJOS::pDotTypes        { "xy-dot", "xy-pole", "xy-zero", "xy-pole-zero" }; // see enum DOT_TYPE
const juce::Identifier  XYDraggerItemJOS::pRadius          { "xy-radius" };
const juce::Identifier  XYDraggerItemJOS::pLineThickness   { "xy-line-thickness" };
const juce::Identifier  XYDraggerItemJOS::pSenseFactor     { "xy-sense-factor" };
const juce::Identifier  XYDraggerItemJOS::pJumpToClick     { "xy-jump-to-click" };

//==============================================================================

class KeyboardItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (KeyboardItem)

    KeyboardItem (MagicGUIBuilder& builder, const juce::ValueTree& node)
      : GuiItem (builder, node),
        keyboard (getMagicState().getKeyboardState(), juce::MidiKeyboardComponent::horizontalKeyboard)
    {
        setColourTranslation (
        {
            { "white-note-color",      juce::MidiKeyboardComponent::whiteNoteColourId },
            { "black-note-color",      juce::MidiKeyboardComponent::blackNoteColourId },
            { "key-separator-line-color", juce::MidiKeyboardComponent::keySeparatorLineColourId },
            { "mouse-over-color",      juce::MidiKeyboardComponent::mouseOverKeyOverlayColourId },
            { "key-down-color",        juce::MidiKeyboardComponent::keyDownOverlayColourId },
        });

        addAndMakeVisible (keyboard);
    }

    void update() override
    {
        auto size = getProperty ("key-width");
        keyboard.setKeyWidth (size.isVoid() ? 50.0f : float (size));

        auto orientation = getProperty ("orientation").toString();
        if (orientation == "vertical-left")
            keyboard.setOrientation (juce::MidiKeyboardComponent::verticalKeyboardFacingLeft);
        else if (orientation == "vertical-right")
            keyboard.setOrientation (juce::MidiKeyboardComponent::verticalKeyboardFacingRight);
        else
            keyboard.setOrientation (juce::MidiKeyboardComponent::horizontalKeyboard);

        // JOS: Set MIDI channel (default to 2 to match GeoKeys firstMidiChannel for guitar plugins)
        auto midiChannel = getProperty ("midi-channel");
        keyboard.setMidiChannel (midiChannel.isVoid() ? 2 : int (midiChannel));

        // JOS: Octave number assigned to middle C (note 60) in the key labels.
        // JUCE's default is 3 (Yamaha/Roland: middle C = C3). Absent => unchanged,
        // so existing plugins keep their current labels. The concert harp sets this
        // to 4 (scientific pitch notation: note 24 = C1 .. note 103 = G7) so the
        // Piano tab agrees with the Strum tabs and the plan's C1..G7 naming.
        auto octaveForMiddleC = getProperty ("octave-for-middle-c");
        if (! octaveForMiddleC.isVoid())
            keyboard.setOctaveForMiddleC (int (octaveForMiddleC));
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, "key-width", SettableProperty::Number, 50.0f, {} });
        props.push_back ({ configNode, "midi-channel", SettableProperty::Number, 2, {} });
        props.push_back ({ configNode, "octave-for-middle-c", SettableProperty::Number, 3, {} });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &keyboard;
    }

private:
    juce::MidiKeyboardComponent keyboard;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (KeyboardItem)
};

//==============================================================================

class DrumpadItem : public GuiItem
{
public:
    static const juce::Identifier  pColumns;
    static const juce::Identifier  pRows;
    static const juce::Identifier  pRootNote;

    FOLEYS_DECLARE_GUI_FACTORY (DrumpadItem)

    DrumpadItem (MagicGUIBuilder& builder, const juce::ValueTree& node)
      : GuiItem (builder, node),
        drumpad (getMagicState().getKeyboardState())
    {
        setColourTranslation (
        {
            { "drumpad-background",   MidiDrumpadComponent::background },
            { "drumpad-fill",         MidiDrumpadComponent::padFill },
            { "drumpad-outline",      MidiDrumpadComponent::padOutline },
            { "drumpad-down-fill",    MidiDrumpadComponent::padDownFill },
            { "drumpad-down-outline", MidiDrumpadComponent::padDownOutline },
            { "drumpad-touch",        MidiDrumpadComponent::touch },
        });

        addAndMakeVisible (drumpad);
    }

    void update() override
    {
        auto rowsVar    = getProperty (pRows);
        auto columnsVar = getProperty (pColumns);

        auto rows = rowsVar.isVoid() ? 3 : int (rowsVar);
        auto columns = columnsVar.isVoid() ? 3 : int (columnsVar);

        drumpad.setMatrix (rows, columns);

        auto rootNote = getProperty (pRootNote);
        if (!rootNote.isVoid())
            drumpad.setRootNote (rootNote);
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, pColumns,  SettableProperty::Number,  3, {}});
        props.push_back ({ configNode, pRows,     SettableProperty::Number,  3, {}});
        props.push_back ({ configNode, pRootNote, SettableProperty::Number, 64, {}});
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &drumpad;
    }

private:
    MidiDrumpadComponent drumpad;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (DrumpadItem)
};
const juce::Identifier  DrumpadItem::pColumns  { "pad-columns" };
const juce::Identifier  DrumpadItem::pRows     { "pad-rows" };
const juce::Identifier  DrumpadItem::pRootNote { "pad-root-note" };

//==============================================================================

class LevelMeterItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (LevelMeterItem)

    LevelMeterItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        setColourTranslation (
        {
            { "background-color", MagicLevelMeter::backgroundColourId },
            { "bar-background-color", MagicLevelMeter::barBackgroundColourId },
            { "outline-color", MagicLevelMeter::outlineColourId },
            { "bar-fill-color", MagicLevelMeter::barFillColourId },
            { "tickmark-color", MagicLevelMeter::tickmarkColourId },
        });

        addAndMakeVisible (meter);
    }

    // JOS FORK ADDITION (2026-08-13): the meter's READING, stated by the layout.
    // See foleys_MagicLevelMeter.h for why none of this can be derived from the
    // data the source carries.
    static const juce::Identifier  pMeterScale;
    static const juce::StringArray pMeterScales;
    static const juce::Identifier  pMeterRangeDb;
    static const juce::Identifier  pMeterOrientation;
    static const juce::StringArray pMeterOrientations;
    static const juce::Identifier  pMeterTicks;

    void update() override
    {
        auto sourceID = configNode.getProperty (IDs::source, juce::String()).toString();
        if (sourceID.isNotEmpty())
            meter.setLevelSource (getMagicState().getObjectWithType<MagicLevelSource>(sourceID));

        // Every one of these falls back to the widget's own default when the
        // layout is silent, so an existing <Meter/> keeps behaving exactly as it
        // did before these properties existed.
        const auto scale = getProperty (pMeterScale).toString();
        meter.setScale (scale == pMeterScales [1] ? MagicLevelMeter::Scale::gainReduction
                                                  : MagicLevelMeter::Scale::dBFS);

        const auto rangeDb = getProperty (pMeterRangeDb);
        meter.setRangeDb (rangeDb.isVoid() ? 0.0f : float (rangeDb));

        const auto orientation = getProperty (pMeterOrientation).toString();
        meter.setOrientation (orientation == pMeterOrientations [1] ? MagicLevelMeter::Orientation::vertical
                            : orientation == pMeterOrientations [2] ? MagicLevelMeter::Orientation::horizontal
                                                                    : MagicLevelMeter::Orientation::automatic);

        const auto ticks = getProperty (pMeterTicks);
        meter.setTickmarksEnabled (ticks.isVoid() || bool (ticks));
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, IDs::source, SettableProperty::Choice, {}, magicBuilder.createObjectsMenuLambda<MagicLevelSource>() });
        props.push_back ({ configNode, pMeterScale, SettableProperty::Choice, pMeterScales [0], magicBuilder.createChoicesMenuLambda (pMeterScales) });
        props.push_back ({ configNode, pMeterRangeDb, SettableProperty::Number, {}, {} });
        props.push_back ({ configNode, pMeterOrientation, SettableProperty::Choice, pMeterOrientations [0], magicBuilder.createChoicesMenuLambda (pMeterOrientations) });
        props.push_back ({ configNode, pMeterTicks, SettableProperty::Toggle, {}, {} });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &meter;
    }

private:
    MagicLevelMeter meter;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (LevelMeterItem)
};
const juce::Identifier  LevelMeterItem::pMeterScale        { "meter-scale" };
const juce::StringArray LevelMeterItem::pMeterScales       { "dbfs", "gain-reduction" };
const juce::Identifier  LevelMeterItem::pMeterRangeDb      { "meter-range-db" };
const juce::Identifier  LevelMeterItem::pMeterOrientation  { "meter-orientation" };
const juce::StringArray LevelMeterItem::pMeterOrientations { "auto", "vertical", "horizontal" };
const juce::Identifier  LevelMeterItem::pMeterTicks        { "meter-ticks" };

//==============================================================================

class MidiLearnItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (MidiLearnItem)

    MidiLearnItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        if (auto* state = dynamic_cast<MagicProcessorState*>(&builder.getMagicState()))
            midiLearn.setMagicProcessorState (state);

        addAndMakeVisible (midiLearn);
    }

    void update() override {}

    juce::Component* getWrappedComponent() override
    {
        return &midiLearn;
    }

private:
    MidiLearnComponent midiLearn;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiLearnItem)
};

//==============================================================================

class MidiDisplayItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (MidiDisplayItem)

    MidiDisplayItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        if (auto* state = dynamic_cast<MagicProcessorState*>(&builder.getMagicState()))
            midiDisplay.setMagicProcessorState (state);

        addAndMakeVisible (midiDisplay);
    }

    void update() override {}

    juce::Component* getWrappedComponent() override
    {
        return &midiDisplay;
    }

private:
    MidiDisplayComponent midiDisplay;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (MidiDisplayItem)
};

//==============================================================================

class ListBoxItem : public GuiItem,
                    public juce::ChangeListener
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (ListBoxItem)

    ListBoxItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        addAndMakeVisible (listBox);
    }

    ~ListBoxItem() override
    {
        if (auto* m = dynamic_cast<juce::ChangeBroadcaster*>(listBox.getListBoxModel()))
            m->removeChangeListener (this);
    }

    void update() override
    {
        if (auto* m = dynamic_cast<juce::ChangeBroadcaster*>(listBox.getListBoxModel()))
            m->removeChangeListener (this);

        auto modelID = configNode.getProperty ("list-box-model", juce::String()).toString();
        if (modelID.isNotEmpty())
        {
            if (auto* model = getMagicState().getObjectWithType<juce::ListBoxModel>(modelID))
            {
                listBox.setModel (model);
                if (auto* m = dynamic_cast<juce::ChangeBroadcaster*>(model))
                    m->addChangeListener (this);
            }
        }
        else
        {
            listBox.setModel (nullptr);
        }
    }

    std::vector<SettableProperty> getSettableProperties() override
    {
        std::vector<SettableProperty> props;
        props.push_back ({ configNode, "list-box-model", SettableProperty::Choice, {}, magicBuilder.createObjectsMenuLambda<juce::ListBoxModel>() });
        return props;
    }

    juce::Component* getWrappedComponent() override
    {
        return &listBox;
    }

    void changeListenerCallback (juce::ChangeBroadcaster*) override
    {
        listBox.updateContent();
    }

private:
    juce::ListBox listBox;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ListBoxItem)
};

//==============================================================================

#if JUCE_MODULE_AVAILABLE_juce_gui_extra && JUCE_WEB_BROWSER
class WebBrowserItem : public GuiItem
{
public:
    FOLEYS_DECLARE_GUI_FACTORY (WebBrowserItem)

    WebBrowserItem (MagicGUIBuilder& builder, const juce::ValueTree& node) : GuiItem (builder, node)
    {
        addAndMakeVisible (browser);
    }

    void update() override
    {
        browser.goToURL (getProperty ("url").toString());
    }

    juce::Component* getWrappedComponent() override
    {
        return &browser;
    }

private:
    juce::WebBrowserComponent browser;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (WebBrowserItem)
};
#endif // JUCE_WEB_BROWSER

void MagicGUIBuilder::registerJUCEFactories()
{
  // IDs below defined in ./foleys_StringDefinitions.h
    registerFactory (IDs::slider, &SliderItem::factory);
    registerFactory (IDs::comboBox, &ComboBoxItem::factory);
    registerFactory (IDs::textButton, &TextButtonItem::factory);
    registerFactory (IDs::toggleButton, &ToggleButtonItem::factory);
    registerFactory (IDs::label, &LabelItem::factory);
    registerFactory (IDs::textEditor, &TextEditorItem::factory);
    registerFactory (IDs::plot, &PlotItem::factory);
    registerFactory (IDs::audioPlot, &AudioPlotItem::factory);
    registerFactory (IDs::xyDragComponent, &XYDraggerItem::factory);
    registerFactory (IDs::xyDragComponentJOS, &XYDraggerItemJOS::factory);
    registerFactory (IDs::keyboardComponent, &KeyboardItem::factory);
    registerFactory (IDs::drumpadComponent, &DrumpadItem::factory);
    registerFactory (IDs::meter, &LevelMeterItem::factory);
    registerFactory ("MidiLearn", &MidiLearnItem::factory);
    registerFactory ("MidiDisplay", &MidiDisplayItem::factory);
    registerFactory (IDs::listBox, &ListBoxItem::factory);

#if JUCE_MODULE_AVAILABLE_juce_gui_extra && JUCE_WEB_BROWSER
    registerFactory (IDs::webBrowser, &WebBrowserItem::factory);
#endif // JUCE_WEB_BROWSER
}

} // namespace foleys
