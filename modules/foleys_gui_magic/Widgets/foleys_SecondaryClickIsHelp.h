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

    A LONG PRESS FOR HELP MOVES NOTHING (round 2, 2026-12-01).  JOS on the iPad: "I find it hard to
    access the long-press tooltip/doc without changing the knob setting."  jos::ParamHelp opens the
    help after a press held 600 ms within 5 px (screen) of where it went down; a finger held on a
    knob moves a little before that, and juce::Slider applied those moves (and began a change
    gesture, so automation, the NRPN send and the subpreset matchers saw them; a toggle flipped on
    the release).  So a PRIMARY press on a widget that reserves its secondary click is HELD BACK:
    Base sees nothing until the press leaves the dead zone (kHelpDeadZonePx, ParamHelp's own
    tolerance, measured the same way, on the screen) - then Base gets the held mouseDown and the
    drag, so a real drag moves exactly as before (a slider that jumps to the touch point gets ONE
    mouseDown at the finger instead, so that step writes the parameter once) - or the press ends: a tap is delivered whole (down
    and up together; a double-click still resets, JUCE sends it after the second up).  When the
    help OPENED on the press (ParamHelp marks the pressed component with helpPressProperty()), the
    press is the help's: nothing reaches Base, not its further drags nor its release - no gesture,
    no value, no toggle.  setPressWaitsForHelp (false) opts a widget out (a performance surface
    that must act at touch-down).

    jos-modules keeps its own copy for its widgets (jos_juce/control/jos_SecondaryClickIsHelp.h):
    this module must not depend on it.
    END JOS
 ==============================================================================
 */

#pragma once

#include <optional>
#include <type_traits>

namespace foleys
{

/** A widget of type Base that ignores a secondary click (the help's gesture) and holds a primary
    press back until it is not a long press for help: see the file note. */
template <typename Base>
class SecondaryClickIsHelp : public Base
{
public:
    using Base::Base;

    /** ParamHelp's long-press tolerance (jos::ParamHelp::dragCancelPx): a press that moves no
        farther than this (screen px) from where it went down may still be a press for help. */
    static constexpr float kHelpDeadZonePx = 5.0f;

    /** The component property jos::ParamHelp sets on the pressed component when a long press
        opened its help (and removes on the next press and the release). */
    static const juce::Identifier& helpPressProperty()
    {
        static const juce::Identifier id { "jos_helpPress" };
        return id;
    }

    /** A secondary press is not this widget's (when it reserves them); a primary one waits. */
    void mouseDown (const juce::MouseEvent& e) override
    {
        held.reset();
        helpPress = e.mods.isPopupMenu() && reservesSecondaryClick();
        if (helpPress)
            return;
        if (waitsForHelp())
        {
            unmark (e);
            held.emplace (e);
            return;
        }
        Base::mouseDown (e);
    }

    /** Nothing while a secondary press is held, nor while a primary one waits in the dead zone. */
    void mouseDrag (const juce::MouseEvent& e) override
    {
        if (helpPress)
            return;
        if (held.has_value())
        {
            if (helpOpened (e))
            {   // the press is the help's from now on
                held.reset();
                helpPress = true;
                return;
            }
            if (e.getScreenPosition().getDistanceFrom (held->getScreenPosition()) <= kHelpDeadZonePx)
                return;
            if (releaseInto (e))
                return;   // Base is already at e: one write for this step
        }
        Base::mouseDrag (e);
    }

    /** The end of a secondary press, or of a press the help took: nothing.  A tap: down and up. */
    void mouseUp (const juce::MouseEvent& e) override
    {
        if (helpPress)
        {
            helpPress = false;
            return;
        }
        if (held.has_value())
        {
            if (helpOpened (e))
            {
                held.reset();
                return;
            }
            release();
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

    /** Hold a primary press back while it may be a long press for help (default yes). */
    void setPressWaitsForHelp (bool shouldWait) noexcept { pressWaits = shouldWait; }

    /** Is a primary press held back right now (down, in the dead zone, no help yet)? */
    bool isPressHeldForHelp() const noexcept { return held.has_value(); }

private:
    bool waitsForHelp() const { return pressWaits && reservesSecondaryClick(); }

    /** Did the help open on this press (on this widget, or the child the press went to)? */
    bool helpOpened (const juce::MouseEvent& e) const
    {
        return this->getProperties().contains (helpPressProperty())
            || (e.eventComponent != nullptr && e.eventComponent->getProperties().contains (helpPressProperty()));
    }

    void unmark (const juce::MouseEvent& e)
    {
        this->getProperties().remove (helpPressProperty());
        if (e.eventComponent != nullptr)
            e.eventComponent->getProperties().remove (helpPressProperty());
    }

    /** Hand the held mouseDown to Base, as it came (the end of a tap). */
    void release()
    {
        const auto down = *held;
        held.reset();
        Base::mouseDown (down);
    }

    /** Hand the held press to Base on the drag `e` that left the dead zone, so that this ONE step writes
        the parameter ONCE.  A slider that JUMPS to the touch point (a linear one not in velocity mode, a
        circular Rotary) would write at the held down's point and again at `e`; its value depends only on
        where the finger IS, so it gets one mouseDown at `e` instead (true: Base is at `e` already).  Any
        other control (a rotary drag knob, velocity mode, a button, a combo) gets the held mouseDown as it
        came, which writes nothing for a slider (no travel yet), and then the drag (false). */
    bool releaseInto (const juce::MouseEvent& e)
    {
        const auto down = *held;
        held.reset();
        if constexpr (std::is_base_of_v<juce::Slider, Base>)
        {
            if (jumpsToTouch())
            {
                Base::mouseDown (juce::MouseEvent (down.source, e.position, down.mods, down.pressure, down.orientation,
                                                   down.rotation, down.tiltX, down.tiltY, down.eventComponent,
                                                   down.originalComponent, e.eventTime, e.position, e.eventTime,
                                                   down.getNumberOfClicks(), false));
                return true;
            }
        }
        Base::mouseDown (down);
        return false;
    }

    /** Does this slider put its value at the touch point on a mouseDown (juce::Slider's absolute drag)? */
    bool jumpsToTouch() const
    {
        if constexpr (std::is_base_of_v<juce::Slider, Base>)
        {
            const auto style = Base::getSliderStyle();
            if (style == juce::Slider::Rotary)
                return true;
            if (Base::isRotary() || style == juce::Slider::IncDecButtons)
                return false;
            return ! Base::getVelocityBasedMode();
        }
        return false;
    }

    bool helpPress = false;
    bool pressWaits = true;
    std::optional<juce::MouseEvent> held;
};

} // namespace foleys
