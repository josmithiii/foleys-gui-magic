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

#pragma once

namespace foleys
{

namespace IDs
{
    static juce::Identifier magic        { "magic" };
    static juce::Identifier resizable    { "resizable" };
    static juce::Identifier resizeCorner { "resize-corner" };
    static juce::Identifier styles       { "Styles" };
    static juce::Identifier style        { "Style" };
    static juce::Identifier dummyItem    { "Dummy" };
    static juce::Identifier view         { "View" };
    static juce::Identifier slider       { "Slider" };
    static juce::Identifier textButton   { "TextButton" };
    static juce::Identifier toggleButton { "ToggleButton" };
    static juce::Identifier label        { "Label" };
    static juce::Identifier textEditor   { "TextEditor" };
    static juce::Identifier listBox      { "ListBox" };
    static juce::Identifier comboBox     { "ComboBox" };
    static juce::Identifier meter        { "Meter" };
    static juce::Identifier plot         { "Plot" };
    static juce::Identifier audioPlot    { "AudioPlot" };
    static juce::Identifier xyDragComponent   { "XYDragComponent" };
    static juce::Identifier xyDragComponentJOS   { "PoleZeroDragComponent" };
    static juce::Identifier keyboardComponent { "KeyboardComponent" };
    static juce::Identifier drumpadComponent  { "DrumpadComponent" };
    static juce::Identifier webBrowser   { "WebBrowserComponent" };

    static juce::Identifier visibility   { "visibility" };
    static juce::Identifier caption      { "caption" };
    static juce::Identifier captionPlacement { "caption-placement" };
    static juce::Identifier captionColour { "caption-color" };
    static juce::Identifier captionSize  { "caption-size" };
    static juce::Identifier lookAndFeel  { "lookAndFeel" };
    static juce::Identifier tooltip      { "tooltip" };
    static juce::Identifier tooltipText       { "tooltip-text" };
    static juce::Identifier tooltipBackground { "tooltip-background" };
    static juce::Identifier tooltipOutline    { "tooltip-outline" };
    // BEGIN JOS: documentation id for a control that has NO parameter -- a
    // TextButton wired to an onClick trigger, say.  The host's tooltip provider
    // is keyed by parameter id, so such controls could never be documented; this
    // gives them a key of their own (GuiItem::configureComponent).
    static juce::Identifier helpID       { "help-id" };
    // END JOS.

    static juce::Identifier accessibility            { "accessibility" };
    static juce::Identifier accessibilityTitle       { "title" };
    static juce::Identifier accessibilityDescription { "description" };
    static juce::Identifier accessibilityHelpText    { "help-text" };
    static juce::Identifier accessibilityFocusOrder  { "focus-order" };

    static juce::Identifier parameter    { "parameter" };
    static juce::Identifier parameterX   { "parameter-x" };
    static juce::Identifier parameterY   { "parameter-y" };
    static juce::Identifier parameterRightClick { "parameter-right-click" };
    static juce::Identifier source       { "source" };

    static juce::Identifier name         { "name" };
    static juce::Identifier selected     { "selected" };
    static juce::Identifier id           { "id" };
    static juce::Identifier styleClass   { "class" };
    static juce::Identifier active       { "active" };

    static juce::Identifier backgroundColour  { "background-color" };
    static juce::Identifier borderColour      { "border-color" };
    static juce::Identifier tabCaption   { "tab-caption" };
    static juce::Identifier tabColour    { "tab-color" };
    static juce::Identifier border       { "border" };
    static juce::Identifier margin       { "margin" };
    static juce::Identifier padding      { "padding" };
    static juce::Identifier radius       { "radius" };

    static juce::Identifier display      { "display" };
    static juce::Identifier repaintHz    { "repaint-hz" };
    static juce::String     contents     { "contents" };
    static juce::String     tabbed       { "tabbed" };
    static juce::String     flexbox      { "flexbox" };
    static juce::Identifier tabHeight    { "tab-height" };
    static juce::Identifier selectedTab  { "tab-selected" };
    // BEGIN JOS: tab-follows="<parameterID>" on a display="tabbed" View makes the
    // selected tab track that parameter's CURRENT TEXT: the tab whose caption
    // equals the choice name is selected.  Name-based on purpose - `tab-selected`
    // stores an INDEX, which reordering tabs silently shifts.  One-way: clicking a
    // tab never writes the parameter.
    static juce::Identifier tabFollows   { "tab-follows" };
    // tab-bar-item="1" on a DIRECT child of a display="tabbed" View: that child
    // is NOT a tab.  It rides at the right-hand end of the tab bar's row (its
    // `width`, else `min-width`, else 80 px wide) and the tab buttons give up
    // that much of the row.  It is no page either: it is not among the
    // container's children (begin()/end()), so tab indices, the tab-selected
    // property and every walker that pairs tab buttons with pages are unmoved.
    // The CPU meter at the end of the instruments' category tab bar is the first one
    // (2026-10-06).  On any other View it is a layout error, reported with ***.
    static juce::Identifier tabBarItem   { "tab-bar-item" };
    // tab-bar-side="left" beside tab-bar-item="1" (2026-11-28, lane guisearch):
    // that item rides at the LEFT end of the row instead, in front of the first
    // tab button (the search magnifier in front of Global).  Left items go left
    // to right in layout order, right items right to left from the end, and the
    // buttons get what lies between.  Only "left" and "right" (the default) are
    // legal; anything else is reported with *** and laid out on the right.  Its
    // own attribute, not a value of tab-bar-item, which reads as a bool.
    static juce::Identifier tabBarSide   { "tab-bar-side" };
    // END JOS

    static juce::Identifier focusContainerType { "focus-container" };
    static juce::String     focusNone          { "focus-none" };
    static juce::String     focusContainer     { "focus-container" };
    static juce::String     focusKeyContainer  { "focus-keyboard-container" };

    static juce::Identifier scrollMode   { "scroll-mode" };
    static juce::String     noScroll         { "no-scroll" };
    static juce::String     scrollHorizontal { "scroll-horizontal" };
    static juce::String     scrollVertical   { "scroll-vertical" };
    static juce::String     scrollBoth       { "scroll" };


    static juce::String     root         { "root" };

    static juce::Identifier nodes     { "Nodes"   };
    static juce::Identifier classes   { "Classes" };
    static juce::Identifier types     { "Types"   };
    static juce::Identifier palettes  { "Palettes" };

    static juce::String dragSelected  { "selected" };
    static juce::String dragParameter { "parameter:" };
    static juce::String dragSource    { "source:" };
    static juce::String dragPlot      { "plot:" };
    static juce::String dragCC        { "dragCC:" };


    static juce::Identifier backgroundImage     { "background-image" };
    static juce::Identifier backgroundAlpha     { "background-alpha" };
    static juce::String     linearGradient      { "linear-gradient" };
    static juce::String     radialGradient      { "radial-gradient" };
    static juce::String     repeatingLinearGradient { "repeating-linear-gradient" };
    static juce::String     repeatingRadialGradient { "repeating-radial-gradient" };

    static juce::Identifier imagePlacement      { "image-placement" };
    static juce::String     imageCentred        { "centred" };
    static juce::String     imageFill           { "fill" };
    static juce::String     imageStretch        { "stretch" };

    static juce::Identifier backgroundGradient  { "background-gradient" };

    static juce::Identifier flexDirection       { "flex-direction" };
    static juce::String     flexDirRow          { "row" };
    static juce::String     flexDirRowReverse   { "row-reverse" };
    static juce::String     flexDirColumn       { "column" };
    static juce::String     flexDirColumnReverse { "column-reverse" };

    static juce::Identifier flexWrap            { "flex-wrap" };
    static juce::String     flexNoWrap          { "nowrap" };
    static juce::String     flexWrapNormal      { "wrap" };
    static juce::String     flexWrapReverse     { "wrap-reverse" };

    static juce::Identifier flexGrow            { "flex-grow" };
    static juce::Identifier flexShrink          { "flex-shrink" };

    static juce::Identifier flexAlignContent    { "flex-align-content" };
    static juce::Identifier flexAlignItems      { "flex-align-items" };
    static juce::Identifier flexJustifyContent  { "flex-justify-content" };
    static juce::Identifier flexAlignSelf       { "flex-align-self" };
    static juce::Identifier flexOrder           { "flex-order" };
    static juce::String     flexStretch         { "stretch" };
    static juce::String     flexStart           { "start" };
    static juce::String     flexEnd             { "end" };
    static juce::String     flexCenter          { "center" };
    static juce::String     flexSpaceBetween    { "space-between" };
    static juce::String     flexSpaceAround     { "space-around" };
    static juce::String     flexAuto            { "auto" };

    static juce::Identifier media       { "media" };
    static juce::Identifier recursive   { "recursive" };
    static juce::Identifier minWidth    { "min-width" };
    static juce::Identifier maxWidth    { "max-width" };
    // JOS 2026-09-05: a View's width when NONE of its visibility-bound
    // descendants is showing (Container::collapseWidthIfEmpty).  The Edit
    // view's left panel keeps its rail (60 px) when both the header and the
    // slider block are hidden, instead of a 390 px hole.
    static juce::Identifier collapseWidth { "collapse-width" };
    static juce::Identifier minHeight   { "min-height" };
    static juce::Identifier maxHeight   { "max-height" };
    static juce::Identifier width       { "width" };
    static juce::Identifier height      { "height" };
    static juce::Identifier aspect      { "aspect" };

    static juce::Identifier posX        { "pos-x" };
    static juce::Identifier posY        { "pos-y" };
    static juce::Identifier posWidth    { "pos-width" };
    static juce::Identifier posHeight   { "pos-height" };

    static juce::Identifier buttonRadioGroup { "button-radio-group" };
    static juce::Identifier buttonRadioValue { "button-radio-value" };

    static juce::Identifier properties  { "Properties" };
    static juce::Identifier lastSize    { "last-size" };
}

} // namespace foleys
