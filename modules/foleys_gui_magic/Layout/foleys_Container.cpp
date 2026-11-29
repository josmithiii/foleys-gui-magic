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

#include "foleys_Container.h"

namespace foleys
{

Container::Container (MagicGUIBuilder& builder, juce::ValueTree node)
  : GuiItem (builder, node)
{
    addAndMakeVisible (viewport);
    viewport.setViewedComponent (&containerBox, false);
    currentTab.addListener (this);
}

Container::~Container()
{
    currentTab.removeListener (this);
}

void Container::update()
{
    configureFlexBox (configNode);

    auto focusType = magicBuilder.getStyleProperty (IDs::focusContainerType, configNode).toString();
    if (focusType == IDs::focusContainer)
        setFocusContainerType (FocusContainerType::focusContainer);
    else if (focusType == IDs::focusKeyContainer)
        setFocusContainerType (FocusContainerType::keyboardFocusContainer);
    else
        setFocusContainerType (FocusContainerType::none);

    for (auto& child : *this)
        child->updateInternal();
    for (auto& item : tabBarItems)    // JOS: tab-bar-item="1", see IDs::tabBarItem
        item->updateInternal();

    setTitle (magicBuilder.getStyleProperty (IDs::accessibilityTitle, configNode).toString());

    const auto display = magicBuilder.getStyleProperty (IDs::display, configNode).toString();
    if (display == IDs::contents)
        setLayoutMode (LayoutType::Contents);
    else if (display == IDs::tabbed)
        setLayoutMode (LayoutType::Tabbed);
    else
        setLayoutMode (LayoutType::FlexBox);

    auto tabHeightProperty = magicBuilder.getStyleProperty (IDs::tabHeight, configNode).toString();
    tabbarHeight = tabHeightProperty.isNotEmpty() ? tabHeightProperty.getIntValue() : 30;

    const auto tabProperty = magicBuilder.getStyleProperty (IDs::selectedTab, configNode).toString();
    if (tabProperty.isNotEmpty())
        currentTab.referTo(getMagicState().getPropertyAsValue(tabProperty));

    auto repaintHz = magicBuilder.getStyleProperty (IDs::repaintHz, configNode).toString();
    if (repaintHz.isNotEmpty())
    {
        refreshRateHz = repaintHz.getIntValue();
        updateContinuousRedraw();
    }

    auto scroll = magicBuilder.getStyleProperty (IDs::scrollMode, configNode).toString();
    if (scroll.isNotEmpty())
    {
        if (scroll == IDs::noScroll)
            scrollMode = ScrollMode::NoScroll;
        else if (scroll == IDs::scrollHorizontal)
            scrollMode = ScrollMode::ScrollHorizontal;
        else if (scroll == IDs::scrollVertical)
            scrollMode = ScrollMode::ScrollVertical;
        else if (scroll == IDs::scrollBoth)
            scrollMode = ScrollMode::ScrollBoth;

        updateLayout();
    }

    // BEGIN JOS: tab-follows="<parameterID>".  Only READ here - the binding is
    // armed at the end of createSubComponents(), because THIS is called before
    // the children exist (MagicGUIBuilder::createGuiItem does updateInternal()
    // then createSubComponents()) and the children's captions are the tab names.
    tabFollowParameterID = magicBuilder.getStyleProperty (IDs::tabFollows, configNode).toString();
    tabFollowAttachment.reset();
    // END JOS
}

void Container::addChildItem (std::unique_ptr<GuiItem> child)
{
    // BEGIN JOS: addAndMakeVisible would end in setVisible(true) and undo a hide
    // the `visibility=` binding already asked for while the item was being
    // configured (createGuiItem configures BEFORE the caller parents it).
    containerBox.addChildComponent (child.get());
    child->applyVisibilityBinding();
    // END JOS
    children.push_back (std::move (child));
}

void Container::createSubComponents()
{
    children.clear();
    tabBarItems.clear();   // JOS: see IDs::tabBarItem
    tabBarItemNodes.clear();

#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
    GuiItem* selectedChild = nullptr;   // JOS: see "gets its dragger back" below
#endif

    for (auto childNode : configNode)
    {
        auto childItem = magicBuilder.createGuiItem (childNode);
        // BEGIN JOS 2026-10-06: tab-bar-item="1" - not a tab and not a page; it
        // goes beside the viewport and rides at the end of the tab bar's row.
        if (childItem && isTabBarItemNode (childNode))
        {
            addChildComponent (childItem.get());
            childItem->applyVisibilityBinding();
            if (childNode.getType() != IDs::view)
                childItem->createSubComponents();
#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
            if (childNode == magicBuilder.getSelectedNode())
                selectedChild = childItem.get();
#endif
            tabBarItems.push_back (std::move (childItem));
            tabBarItemNodes.push_back (childNode);   // JOS 2026-11-28: its tab-bar-side, read live
            continue;
        }
        // END JOS
        if (childItem)
        {
            // BEGIN JOS: see addChildItem - add hidden, then honour the binding.
            containerBox.addChildComponent (childItem.get());
            childItem->applyVisibilityBinding();

            // ONE BUILD PER <View>, NOT 2^depth (2026-09-24).  createGuiItem()
            // has ALREADY called createSubComponents() on a View it made, so the
            // upstream line here, unconditional, threw that whole subtree away
            // and built it again -- at every level, so an item d Views deep was
            // constructed 2^d times.  PBass's GeoKeys was built 16 times per
            // editor (16 CoreMIDI sources), deeper items more, and every
            // discarded copy left its messages in the queue: ~40 s of backlog
            // after launch, which starved PGM's async `tab-selected`
            // notifications (the --screenshot-tab race of 2026-09-24).  Only a
            // View is built by createGuiItem; any other item (a factory-made
            // Container included) still gets its call here.
            if (childNode.getType() != IDs::view)
                childItem->createSubComponents();
            // END JOS

#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
            if (childNode == magicBuilder.getSelectedNode())
                selectedChild = childItem.get();
#endif

            children.push_back (std::move (childItem));
        }
    }

#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
    // BEGIN JOS (from Nick, shared/JUCE 7000ccc66d): a rebuilt child whose
    // node is selected gets its dragger back.  The builder hands a dragger
    // out only in setSelectedNode, which returns at once for the node that is
    // already selected -- so a selected item this rebuilt (dragged in the GUI
    // tree onto another View, or moved back by Undo/Redo: both re-parent the
    // node and rebuild both Views) could not be dragged until it was
    // deselected and selected again.  Called after ALL children are added:
    // setDraggable reads the parent's layout type and brings the item to the
    // front, and keeps its own rules (Contents parent only, never the root).
    // Edit mode off clears the selection, so outside the editor this is inert.
    if (selectedChild != nullptr)
        selectedChild->setDraggable (true);
    // END JOS
#endif

    updateLayout();
    updateContinuousRedraw();

    // BEGIN JOS: arm tab-follows LAST - the children are the tabs, `currentTab`
    // already refers to its `tab-selected` property, and the initial update sent
    // from here is therefore what OVERRIDES a persisted tab at startup.
    updateTabFollowParameter();
    // END JOS
}

GuiItem* Container::findGuiItemWithId (const juce::String& name)
{
    if (configNode.getProperty (IDs::id, juce::String()).toString() == name)
        return this;

    for (auto& item : children)
        if (auto* matching = item->findGuiItemWithId (name))
            return matching;

    for (auto& item : tabBarItems)    // JOS: see IDs::tabBarItem
        if (auto* matching = item->findGuiItemWithId (name))
            return matching;

    return nullptr;
}

GuiItem* Container::findGuiItem (const juce::ValueTree& node)
{
    if (node == configNode)
        return this;

    for (auto& child : children)
        if (auto* item = child->findGuiItem (node))
            return item;

    for (auto& child : tabBarItems)    // JOS: see IDs::tabBarItem
        if (auto* item = child->findGuiItem (node))
            return item;

    return nullptr;
}

void Container::setLayoutMode (LayoutType layoutToUse)
{
    layout = layoutToUse;
    if (layout == LayoutType::Tabbed)
    {
        updateTabbedButtons();
    }
    else
    {
        tabbedButtons.reset();
        for (auto& child : children)
            // BEGIN JOS: was setVisible(true), which un-collapsed a child whose
            // `visibility=` binding wanted it hidden, every time a container
            // left Tabbed layout.
            child->applyVisibilityBinding();
            // END JOS
    }

    updateLayout();
}

LayoutType Container::getLayoutMode() const
{
    return layout;
}

// BEGIN JOS 2026-09-05: collapse-width (see the header)
bool Container::hasVisibleBoundDescendant() const
{
    for (auto& child : children)
    {
        if (! child->isVisible())
            continue;
        if (child->isVisibilityBound())
            return true;
        if (auto* sub = dynamic_cast<Container*> (child.get()))
            if (sub->hasVisibleBoundDescendant())
                return true;
    }
    return false;
}

float Container::collapseWidth() const
{
    const auto v = magicBuilder.getStyleProperty (IDs::collapseWidth, configNode);
    return v.isVoid() ? 0.0f : (float) v;
}

float Container::collapseWidthIfEmpty() const
{
    const auto w = collapseWidth();
    if (w <= 0.0f || hasVisibleBoundDescendant())
        return 0.0f;
    return w;
}
// END JOS

void Container::resized()
{
    updateLayout();
}

void Container::updateLayout()
{
    if (children.empty())
        return;

    viewport.setBackgroundColour (decorator.getBackgroundColour());

    if (layout != LayoutType::Tabbed)
        tabbedButtons.reset();

    viewport.setBounds (getClientBounds());
    viewport.setScrollBarsShown (scrollMode == ScrollMode::ScrollVertical || scrollMode == ScrollMode::ScrollBoth,
                                 scrollMode == ScrollMode::ScrollHorizontal || scrollMode == ScrollMode::ScrollBoth);
    auto clientBounds = viewport.getLocalBounds();

    if (layout == LayoutType::FlexBox)
    {
        // BEGIN JOS: an INVISIBLE child gets no FlexItem, so it gives its space
        // back to its siblings instead of leaving a hole.  Upstream added one
        // for every child regardless, which is why TubePreampPanel.xml had to
        // record a hidden knob's gap as a "KNOWN COSMETIC LIMIT".  What flips
        // the visibility is `visibility="<parameter-or-property>"` on the item;
        // GuiItem::setVisibleAndRelayout calls back in here when it changes.
        //
        // Only the FlexBox layout collapses.  A Tabbed container decides its
        // children's visibility itself (updateSelectedTab, below), and an
        // absolute-positioned Contents container has no flow to reclaim, so
        // `visibility=` on a tab PAGE is still just a hide.
        flexBox.items.clear();
        for (auto& child : children)
            if (child->isVisible())
            {
                auto item = child->getFlexItem();
                // JOS 2026-09-05: a collapsible child with nothing bound showing
                // is laid out at its collapse-width, no grow, no shrink.
                if (auto* sub = dynamic_cast<Container*> (child.get()))
                    if (const auto w = sub->collapseWidthIfEmpty(); w > 0.0f)
                    {
                        item.width = item.minWidth = item.maxWidth = w;
                        item.flexGrow = 0.0f;
                        item.flexShrink = 0.0f;
                    }
                flexBox.items.add (item);
            }

        auto overall = clientBounds;
        flexBox.performLayout (overall);

        if (scrollMode != ScrollMode::NoScroll)
        {
            // check sizes (a collapsed child keeps stale bounds - skip it, or
            // the scrolled extent would still reserve the space it gave up)
            for (auto& child : children)
                if (child->isVisible())
                    overall = overall.getUnion (child->getBounds());

            containerBox.setBounds (overall);

            if (scrollMode == ScrollMode::ScrollHorizontal && viewport.isHorizontalScrollBarShown())
                overall.removeFromBottom (viewport.getScrollBarThickness());
            else if (scrollMode == ScrollMode::ScrollVertical && viewport.isVerticalScrollBarShown())
                overall.removeFromRight (viewport.getScrollBarThickness());

            flexBox.performLayout (overall);
        }

        containerBox.setBounds (overall);
    }
    else if (layout == LayoutType::Tabbed)
    {
        if (tabbedButtons) {
            containerBox.setBounds(clientBounds);
            updateTabbedButtons();
            // JOS 2026-10-06: tab-bar-item="1" children take the row's right end
            // (or its left end, tab-bar-side="left", 2026-11-28).
            auto barRow = clientBounds.removeFromTop (tabbarHeight);
            tabbedButtons->setBounds (layoutTabBarItems (barRow));
        }

        for (auto& child : children)
            child->setBounds (clientBounds);
    }
    else // layout == Layout::Contents
    {
        containerBox.setBounds (clientBounds);

        for (auto& child : children)
            child->setBounds (child->resolvePosition (clientBounds));
    }

    for (auto& child : children)
        child->updateLayout();

    // JOS: a tab-bar item outside Tabbed layout has no row to ride in.
    if (layout != LayoutType::Tabbed)
        for (auto& item : tabBarItems)
            item->setBounds ({});
    for (auto& item : tabBarItems)
        item->updateLayout();
}

// BEGIN JOS 2026-10-06: tab-bar-item="1" - see IDs::tabBarItem.
bool Container::isTabBarItemNode (const juce::ValueTree& node) const
{
    if (! static_cast<bool> (node.getProperty (IDs::tabBarItem, false)))
        return false;

    if (layout != LayoutType::Tabbed)
    {
        // FAIL LOUD: the attribute promises a place that only a tab bar has.
        std::cerr << "*** foleys::Container: <" << node.getType().toString()
                  << " tab-bar-item=\"1\"> is a child of a View that is not display=\"tabbed\""
                     "; laid out as an ordinary child\n";
        jassertfalse;
        return false;
    }
    return true;
}

juce::Rectangle<int> Container::layoutTabBarItems (juce::Rectangle<int> barRow)
{
    // barRow is in the viewport's coordinates; the items are OUR children.
    auto row = barRow.translated (viewport.getX(), viewport.getY());
    const auto offset = juce::Point<int> (viewport.getX(), viewport.getY());

    // `width`, else `min-width`, else 80 px: what configureFlexBoxItem read.
    auto widthOf = [] (GuiItem& item)
    {
        const auto& flex = item.getFlexItem();
        return flex.width > 0.0f ? juce::roundToInt (flex.width)
             : flex.minWidth > 0.0f ? juce::roundToInt (flex.minWidth)
             : 80;
    };
    // tab-bar-side="left" (2026-11-28): see IDs::tabBarSide.  FAIL LOUD on any
    // value but left / right, once per node, and lay it out on the right.
    auto isLeft = [this] (size_t i)
    {
        if (i >= tabBarItemNodes.size())
            return false;
        const auto& node = tabBarItemNodes[i];
        const auto side = node.getProperty (IDs::tabBarSide, juce::String()).toString().trim();
        if (side.isEmpty() || side == "right")
            return false;
        if (side == "left")
            return true;
        static std::set<juce::String> reported;
        const auto key = node.getType().toString() + "/" + node.getProperty (IDs::id, juce::String()).toString() + "/" + side;
        if (reported.insert (key).second)
            std::cerr << "*** foleys::Container: <" << node.getType().toString()
                      << " tab-bar-side=\"" << side << "\">: only \"left\" or \"right\"; laid out on the right\n";
        return false;
    };

    // Left to right, so the FIRST left item in the layout is the leftmost one.
    for (size_t i = 0; i < tabBarItems.size(); ++i)
        if (tabBarItems[i]->isVisible() && isLeft (i))
            tabBarItems[i]->setBounds (row.removeFromLeft (juce::jmin (widthOf (*tabBarItems[i]), row.getWidth())));

    // Right to left, so the LAST item in the layout is the rightmost one.
    for (size_t i = tabBarItems.size(); i-- > 0;)
        if (tabBarItems[i]->isVisible() && ! isLeft (i))
            tabBarItems[i]->setBounds (row.removeFromRight (juce::jmin (widthOf (*tabBarItems[i]), row.getWidth())));

    return row - offset;   // back in the viewport's coordinates, for the buttons
}
// END JOS

void Container::updateColours()
{
    decorator.updateColours (magicBuilder, configNode);

    for (auto& child : children)
        child->updateColours();
    for (auto& item : tabBarItems)    // JOS: see IDs::tabBarItem
        item->updateColours();

    repaint();
}

void Container::updateContinuousRedraw()
{
    stopTimer();
    plotComponents.clear();
    audioPlotComponents.clear();

    for (auto& child : children)
    {
        if (auto* p = dynamic_cast<MagicPlotComponent*>(child->getWrappedComponent()))
            plotComponents.push_back (p);
        if (auto* p = dynamic_cast<MagicAudioPlotComponent*>(child->getWrappedComponent()))
            audioPlotComponents.push_back (p);
    }

    if (! plotComponents.empty() || ! audioPlotComponents.empty())
        startTimerHz (refreshRateHz);
}

void Container::updateTabbedButtons()
{
    tabbedButtons = std::make_unique<juce::TabbedButtonBar>(juce::TabbedButtonBar::TabsAtTop);
    containerBox.addAndMakeVisible (*tabbedButtons);

    for (auto& child : children)
    {
        tabbedButtons->addTab (child->getTabCaption ("Tab " + juce::String (tabbedButtons->getNumTabs())),
                               child->getTabColour(), -1);
    }

    tabbedButtons->addChangeListener (this);
    tabbedButtons->setCurrentTabIndex (currentTab.getValue(), false);
    updateSelectedTab();
}

void Container::configureFlexBox (const juce::ValueTree& node)
{
    flexBox = juce::FlexBox();

    const auto direction = magicBuilder.getStyleProperty (IDs::flexDirection, node).toString();
    if (direction == IDs::flexDirRow)
        flexBox.flexDirection = juce::FlexBox::Direction::row;
    else if (direction == IDs::flexDirRowReverse)
        flexBox.flexDirection = juce::FlexBox::Direction::rowReverse;
    else if (direction == IDs::flexDirColumn)
        flexBox.flexDirection = juce::FlexBox::Direction::column;
    else if (direction == IDs::flexDirColumnReverse)
        flexBox.flexDirection = juce::FlexBox::Direction::columnReverse;

    const auto wrap = magicBuilder.getStyleProperty (IDs::flexWrap, node).toString();
    if (wrap == IDs::flexWrapNormal)
        flexBox.flexWrap = juce::FlexBox::Wrap::wrap;
    else if (wrap == IDs::flexWrapReverse)
        flexBox.flexWrap = juce::FlexBox::Wrap::wrapReverse;
    else
        flexBox.flexWrap = juce::FlexBox::Wrap::noWrap;

    const auto alignContent = magicBuilder.getStyleProperty (IDs::flexAlignContent, node).toString();
    if (alignContent == IDs::flexStart)
        flexBox.alignContent = juce::FlexBox::AlignContent::flexStart;
    else if (alignContent == IDs::flexEnd)
        flexBox.alignContent = juce::FlexBox::AlignContent::flexEnd;
    else if (alignContent == IDs::flexCenter)
        flexBox.alignContent = juce::FlexBox::AlignContent::center;
    else if (alignContent == IDs::flexSpaceAround)
        flexBox.alignContent = juce::FlexBox::AlignContent::spaceAround;
    else if (alignContent == IDs::flexSpaceBetween)
        flexBox.alignContent = juce::FlexBox::AlignContent::spaceBetween;
    else
        flexBox.alignContent = juce::FlexBox::AlignContent::stretch;

    const auto alignItems = magicBuilder.getStyleProperty (IDs::flexAlignItems, node).toString();
    if (alignItems == IDs::flexStart)
        flexBox.alignItems = juce::FlexBox::AlignItems::flexStart;
    else if (alignItems == IDs::flexEnd)
        flexBox.alignItems = juce::FlexBox::AlignItems::flexEnd;
    else if (alignItems == IDs::flexCenter)
        flexBox.alignItems = juce::FlexBox::AlignItems::center;
    else
        flexBox.alignItems = juce::FlexBox::AlignItems::stretch;

    const auto justify = magicBuilder.getStyleProperty (IDs::flexJustifyContent, node).toString();
    if (justify == IDs::flexEnd)
        flexBox.justifyContent = juce::FlexBox::JustifyContent::flexEnd;
    else if (justify == IDs::flexCenter)
        flexBox.justifyContent = juce::FlexBox::JustifyContent::center;
    else if (justify == IDs::flexSpaceAround)
        flexBox.justifyContent = juce::FlexBox::JustifyContent::spaceAround;
    else if (justify == IDs::flexSpaceBetween)
        flexBox.justifyContent = juce::FlexBox::JustifyContent::spaceBetween;
    else
        flexBox.justifyContent = juce::FlexBox::JustifyContent::flexStart;
}

void Container::timerCallback()
{
    auto needsRepaint = false;

    // BEGIN JOS: a plot that is NOT ON SCREEN must not drive the repaint.
    //
    // The plot SOURCES keep filling from the audio thread whatever the GUI is
    // showing, so a hidden plot's needsUpdate() is true on essentially every
    // tick.  Since one repaint here repaints the WHOLE containerBox, a single
    // plot sitting on an unselected tab (or in a collapsed panel) was enough to
    // repaint the tab you ARE looking at at the container's full repaint-hz,
    // forever -- and every string-analyzer layout in jos-juce-plugins has four
    // to six of them.
    //
    // The filter is here rather than in updateContinuousRedraw(), where the
    // lists are BUILT, for two reasons: visibility is dynamic (a tab switch
    // never rebuilds them), and at build time nothing is showing yet --
    // createSubComponents() runs before the editor is on a peer, so filtering
    // there would find every child hidden and never start the timer at all.
    //
    // Skipping is safe and self-healing: MagicPlotComponent compares its own
    // lastDataTimestamp against the source's, so a plot that comes back into
    // view reports needsUpdate() immediately and paints the current frame.
    for (auto p : plotComponents)
        if (p && p->isShowing()) needsRepaint |= p->needsUpdate();

    for (auto p : audioPlotComponents)
        if (p && p->isShowing()) needsRepaint |= p->needsUpdate();
    // END JOS

    if (needsRepaint)
        containerBox.repaint();

}

void Container::changeListenerCallback (juce::ChangeBroadcaster*)
{
    currentTab = tabbedButtons ? tabbedButtons->getCurrentTabIndex() : 0;
    updateSelectedTab();
}

void Container::valueChanged (juce::Value& source)
{
    // BEGIN JOS: refersToSameSourceAs, NOT operator==.  juce::Value::operator==
    // compares by VALUE (juce_Value.cpp:206 -- `value->getValue() == other`), so
    // ANY Value this item listens to that happens to hold the same thing as
    // currentTab tested equal.  With `visibility=` on a <View>, switching a
    // panel OFF sent a `false` here, false == the untouched currentTab (void),
    // and a container with no tabs at all ran updateSelectedTab() -- whose body
    // is `child->setVisible (currentTab == index++)`, i.e. it hid every child
    // but the first.  Switching the panel back on then restored the PANEL and
    // not its contents: JOS's ADSR box came back with Attack alone, Decay / Sus
    // / Rel gone for good (2026-08-26).
    //
    // The layout check is belt and braces: only a Tabbed container has tabs to
    // select, and updateSelectedTab() is destructive to any other kind.
    if (layout == LayoutType::Tabbed && source.refersToSameSourceAs (currentTab))
      updateSelectedTab();

    // Chain to the base, which owns the `visibility=` property binding.  Without
    // this a <View> bound to a PROPERTY never hid - the override swallowed its
    // own visibility notifications.
    GuiItem::valueChanged (source);
    // END JOS
}

void Container::updateSelectedTab()
{
    // BEGIN JOS: read the index ONCE, as an int.
    //
    //  * The tab BAR was never told.  This only ever set child visibility, so the
    //    bar happened to agree simply because the click that moved it was what
    //    called us.  Any OTHER writer of the `tab-selected` property - a restored
    //    session, tab-follows, host automation - swapped the visible page and left
    //    the highlight on the old tab.  updateTabbedButtons() re-synced it, but
    //    only on the next resize.
    //  * `currentTab == index` compared a juce::var to an int, and a VOID var
    //    (what an unset `tab-selected` property reads as) equals nothing at all -
    //    not even 0 - so a container whose property had never been written hid
    //    EVERY page.  var-to-int is 0 for void, i.e. "no selection means tab 0",
    //    which is what the tab bar itself already assumed.
    int selected = static_cast<int> (currentTab.getValue());

    // A STALE INDEX MUST NOT HIDE EVERY PAGE (2026-09-06).  The guard below
    // clamps the tab BAR, and the loop at the bottom does not - so an index
    // past the last child set every child invisible and the container came up
    // EMPTY.  That is not hypothetical: `tab-selected` persists an INDEX with
    // the session, so DELETING a tab strands every session that had one of the
    // removed pages open.  Four Perform layouts lost their last two tabs on
    // 2026-09-06 (Settings and All Plots), which is how this was found.
    //
    // OUT OF RANGE MEANS TAB 0, not the last tab, for the reason the paragraph
    // above already gives for a VOID property: "no selection means tab 0" is
    // this function's existing rule, and a selection that no longer exists is
    // as good as none.  It is also the better landing: tab 0 of a keyboard
    // strip is the playing surface and tab 0 of a settings strip is Enables,
    // where the last tab is whatever happens to sit at the end.  One rule
    // covers a negative index too.
    //
    // SELF-HEALING, once: the clamped value is written back through the same
    // Value the property lives in, so the session stops being stale the moment
    // it is noticed.  Writing it here is the idiom selectTabByName() already
    // uses - the listener fires asynchronously and re-enters this function,
    // which is idempotent and, by then, in range.
    if (const int numPages = static_cast<int> (children.size());
        numPages > 0 && ! juce::isPositiveAndBelow (selected, numPages))
    {
        if (! reportedStaleTab)
        {
            reportedStaleTab = true;
            std::cerr << "*** foleys::Container: `tab-selected` persisted index "
                      << selected << " but this container has " << numPages
                      << " page(s) -- a saved session naming a tab that no longer"
                         " exists.  Selecting tab 0 and writing that back.\n";
        }
        selected = 0;
        currentTab = selected;
    }

    if (tabbedButtons != nullptr
        && tabbedButtons->getCurrentTabIndex() != selected
        && juce::isPositiveAndBelow (selected, tabbedButtons->getNumTabs()))
        tabbedButtons->setCurrentTabIndex (selected, /* sendChangeMessage */ false);
    // END JOS

    int index = 0;
    for (auto& child : children)
        child->setVisible (selected == index++);
}

// BEGIN JOS: tab-follows="<parameterID>" - the selected tab tracks a parameter's
// current CHOICE TEXT.  See IDs::tabFollows for why the match is by name.
void Container::updateTabFollowParameter()
{
    tabFollowAttachment.reset();

    if (layout != LayoutType::Tabbed || tabFollowParameterID.isEmpty())
        return;

    auto* parameter = getMagicState().getParameter (tabFollowParameterID);

    if (parameter == nullptr)
    {
        // FAIL LOUD: a layout naming a parameter that does not exist is a typo,
        // and a silently dead binding is exactly what this repo's attribute lints
        // exist to prevent.
        DBG ("*** tab-follows=\"" << tabFollowParameterID << "\": no such parameter");
        jassertfalse;
        return;
    }

    // ParameterAttachment marshals to the message thread for us, so selectTabByName
    // - which touches Components - is never reached from the audio thread.  The
    // callback carries the DENORMALISED value; ask the parameter to spell THAT one
    // rather than re-reading whatever it holds by the time we run.
    tabFollowAttachment = std::make_unique<juce::ParameterAttachment>(
        *parameter,
        [this, parameter] (float newValue)
        {
            selectTabByName (parameter->getText (parameter->convertTo0to1 (newValue), 128));
        },
        nullptr);

    tabFollowAttachment->sendInitialUpdate();
}

void Container::selectTabByName (const juce::String& tabName)
{
    if (layout != LayoutType::Tabbed || tabName.isEmpty())
        return;

    int index = 0;
    for (auto& child : children)
    {
        if (child->getTabCaption ({}).equalsIgnoreCase (tabName))
        {
            // Writing the Value persists the choice through `tab-selected`, but
            // its listeners fire ASYNCHRONOUSLY, so select here too rather than
            // waiting a message loop.  updateSelectedTab() re-reads currentTab,
            // which setValue has already updated, and is idempotent when the
            // async notification arrives and runs it again.
            currentTab = index;
            updateSelectedTab();
            return;
        }

        ++index;
    }

    // No tab of that name: leave the selection where the player put it.  That is
    // the feature, not a miss - "All", "HOPO" and "ADSR" name no exciter, and a
    // Perform view offers a deliberate SUBSET of the editor's tabs.
}
// END JOS

std::vector<std::unique_ptr<GuiItem>>::iterator Container::begin()
{
    return children.begin();
}

std::vector<std::unique_ptr<GuiItem>>::iterator Container::end()
{
    return children.end();
}

#if FOLEYS_SHOW_GUI_EDITOR_PALLETTE
void Container::setEditMode (bool shouldEdit)
{
    for (auto& child : children)
        child->setEditMode (shouldEdit);
    for (auto& item : tabBarItems)    // JOS: see IDs::tabBarItem
        item->setEditMode (shouldEdit);

    GuiItem::setEditMode (shouldEdit);
}
#endif

//==============================================================================

Container::Scroller::Scroller (Container& ownerToUse)
: owner (ownerToUse) {}

void Container::Scroller::paint (juce::Graphics& g)
{
    auto b = owner.getClientBounds();
    owner.decorator.drawDecorator (g, {-b.getX(), -b.getY(), owner.getWidth(), owner.getHeight()});
}

void Container::Scroller::setBackgroundColour (juce::Colour colour)
{
    backgroundColour = colour;
    setOpaque (backgroundColour.isOpaque());
}

} // namespace foleys
