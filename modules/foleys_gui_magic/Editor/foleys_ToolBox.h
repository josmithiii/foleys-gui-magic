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

#include <juce_gui_basics/juce_gui_basics.h>

#include "foleys_GUITreeEditor.h"
#include "foleys_PropertiesEditor.h"
#include "foleys_Palette.h"

namespace foleys
{

class MagicGUIBuilder;

/**
 The Toolbox defines a floating window, that allows live editing of the currently loaded GUI.
 */
class ToolBox  : public juce::Component,
                 public juce::DragAndDropContainer,
                 public juce::KeyListener,
                 private juce::MultiTimer
{
public:
    /**
     Create a ToolBox floating window to edit the currently shown GUI.
     The window will float attached to the edited window.

     @param parent is the window to attach to
     @param builder is the builder instance that manages the GUI
     */
    ToolBox (juce::Component* parent, MagicGUIBuilder& builder);
    ~ToolBox() override;

    enum PositionOption  { left, right, detached };

    void loadDialog();
    void saveDialog();

    void loadGUI (const juce::File& file);
    bool saveGUI (const juce::File& file);

    void paint (juce::Graphics& g) override;

    void resized() override;

    void timerCallback (int timer) override;

    void setSelectedNode (const juce::ValueTree& node);
    void setNodeToEdit (juce::ValueTree node);

    void setToolboxPosition (PositionOption position);

    void stateWasReloaded();

    // BEGIN JOS (2026-10-10): the GUI tree was REPLACED under a live editor
    // (MagicGUIState::setGuiValueTree -> MagicGUIBuilder::valueTreeRedirected,
    // e.g. an Edit <-> Perform layout swap).  Points the tree and properties
    // panels at the new tree WITHOUT stateWasReloaded()'s updateComponents():
    // the builder has just built (or re-adopted from its view cache) the new
    // root, and a second updateComponents() on the same node is a full rebuild.
    void guiTreeWasReplaced();
    // END JOS

    bool keyPressed (const juce::KeyPress& key) override;
    bool keyPressed (const juce::KeyPress& key, juce::Component* originalComponent) override;

    static juce::PropertiesFile::Options getApplicationPropertyStorage();

    void setLastLocation (juce::File file);

private:
    enum Timers : int
    {
        WindowDrag=1,
        AutoSave
    };

    static juce::String positionOptionToString (PositionOption option);
    static PositionOption positionOptionFromString (const juce::String& text);

    static std::unique_ptr<juce::FileFilter> getFileFilter();

    juce::Component::SafePointer<juce::Component> parent;

    MagicGUIBuilder&            builder;
    juce::UndoManager&          undo;
    juce::ApplicationProperties appProperties;

    juce::TextButton    fileMenu   { TRANS ("File...") };
    juce::TextButton    viewMenu   { TRANS ("View...") };

    juce::TextButton    undoButton { TRANS ("Undo") };

    juce::TextButton    editSwitch { TRANS ("Edit") };

    PositionOption      positionOption      { left };

    GUITreeEditor       treeEditor          { builder };
    PropertiesEditor    propertiesEditor    { builder };
    Palette             palette             { builder };

    juce::StretchableLayoutManager    resizeManager;
    juce::StretchableLayoutResizerBar resizer1 { &resizeManager, 1, false };
    juce::StretchableLayoutResizerBar resizer3 { &resizeManager, 3, false };

    std::unique_ptr<juce::FileBrowserComponent> fileBrowser;
    juce::File                                  lastLocation;
    juce::File                                  autoSaveFile;

    // BEGIN JOS (2026-10-18): the autosave holds UNSAVED EDITS only.  Stock
    // foleys rewrote it every 10 s whether or not anything had changed, under a
    // fresh getNonexistentChildFile name per ToolBox, and deleted it on exit only
    // when it matched lastLocation - which, for a resources FOLDER, is a
    // magic.xml that does not exist.  So every launch with the editor palette
    // left one more magic.sav(N).xml behind (42 in Instruments/ in two weeks).
    // Now: one fixed name, written only when the layout differs from the one
    // last loaded or saved, and removed once it no longer holds anything unsaved.
    juce::String layoutText();                     ///< the GUI tree as saveGUI writes it
    bool writeLayout (const juce::File& file, const juce::String& text);
    void markLayoutClean();                        ///< the showing layout is now the saved one
    void discardAutoSave();                        ///< delete OUR autosave of the showing layout
    void releaseAutoSave (const juce::String& why);///< leave it on disk: it holds edits of a tree no longer showing

    juce::String cleanText;                        ///< layoutText() as last loaded, saved or installed
    juce::String autoSavedText;                    ///< what THIS ToolBox last wrote to autoSaveFile
    bool         autoSaveIsLive = false;           ///< autoSaveFile holds edits of the tree now showing
    // END JOS

    void updateToolboxPosition();
    juce::ResizableCornerComponent resizeCorner { this, nullptr };
    juce::ComponentDragger componentDragger;

    void mouseDown (const juce::MouseEvent& e) override;
    void mouseDrag (const juce::MouseEvent& e) override;

    JUCE_DECLARE_NON_COPYABLE_WITH_LEAK_DETECTOR (ToolBox)
};

} // namespace foleys
