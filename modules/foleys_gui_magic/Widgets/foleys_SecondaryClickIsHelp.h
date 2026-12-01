/*
 ==============================================================================
    BEGIN JOS (jos-juce-plugins lane fxpanel tips, 2026-12-01)

    A RIGHT-CLICK IS HELP ONLY.  JOS: "Rightclick help works, but right-click also sets the knob.
    Since left-click sets the knob, we don't need right-click to do it also."

    jos::ParamHelp (jos-modules) listens to the editor and opens a parameter's help on a secondary
    click: a right-click, a Control-click on the Mac, a two-finger tap on a trackpad - everything
    juce::ModifierKeys::isPopupMenu() calls one.  A listener runs AFTER the component's own handler
    and cannot stop it, so the control itself must not act on that press: juce::Slider begins a
    change gesture and drags (a value), juce::Button presses on any button and clicks on the
    mouse-up (a drag of the press is enough to arm it), juce::ComboBox opens its menu.

    SecondaryClickIsHelp<Base> passes such a press by: no mouseDown, no mouseDrag, no mouseUp for
    it, and no mouseDoubleClick (a right double-click would reset a slider to its default).  A
    left click is untouched, and the listeners still see every event (JUCE calls them whatever
    the component did), so the help opens.  MIDI learn is a DRAG from the MidiLearn item onto the
    control (GuiItem::itemDropped), which this never sees.

    reservesSecondaryClick() says whether this widget reserves the press (default yes); a button
    that runs an action (not bound to a parameter) answers no and keeps its old behaviour.

    jos-modules keeps its own copy for its widgets (jos_juce/control/jos_SecondaryClickIsHelp.h):
    this module must not depend on it.
    END JOS
 ==============================================================================
 */

#pragma once

namespace foleys
{

/** A widget of type Base that ignores a secondary click (the help's gesture): see the file note. */
template <typename Base>
class SecondaryClickIsHelp : public Base
{
public:
    using Base::Base;

    /** A secondary press is not this widget's (when it reserves them). */
    void mouseDown (const juce::MouseEvent& e) override
    {
        helpPress = e.mods.isPopupMenu() && reservesSecondaryClick();
        if (! helpPress)
            Base::mouseDown (e);
    }

    /** Nothing while a secondary press is held. */
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (! helpPress)
            Base::mouseDrag (e);
    }

    /** The end of a secondary press: nothing. */
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (helpPress)
        {
            helpPress = false;
            return;
        }
        Base::mouseUp (e);
    }

    /** A secondary double-click: nothing (a slider's would reset it to its default). */
    void mouseDoubleClick (const juce::MouseEvent& e) override
    {
        if (! (e.mods.isPopupMenu() && reservesSecondaryClick()))
            Base::mouseDoubleClick (e);
    }

    /** Is a secondary press reserved for the help?  Yes by default. */
    virtual bool reservesSecondaryClick() const { return true; }

private:
    bool helpPress = false;
};

} // namespace foleys
