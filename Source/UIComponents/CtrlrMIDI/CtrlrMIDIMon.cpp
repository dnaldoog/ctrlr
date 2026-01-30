#include "stdafx.h"
#include "CtrlrManager/CtrlrManager.h"
#include "CtrlrUtilities.h"
#include "CtrlrProcessor.h"
#include "CtrlrMIDIMon.h"

CtrlrMIDIMon::CtrlrMIDIMon (CtrlrManager &_owner)
    : owner(_owner), logIn(false), logOut(false),
      resizer (0),
      outMon (0),
      inMon (0)
{
    addAndMakeVisible (resizer = new StretchableLayoutResizerBar (&layoutManager, 1, false));

    addAndMakeVisible (outMon = new CodeEditorComponent (outputDocument, 0));
    outMon->setName (L"outMon");

    addAndMakeVisible (inMon = new CodeEditorComponent (inputDocument, 0));
    inMon->setName (L"inMon");

	layoutManager.setItemLayout (0, -0.001, -1.0, -0.49);
 	layoutManager.setItemLayout (1, -0.001, -0.01, -0.01);
 	layoutManager.setItemLayout (2, -0.001, -1.0, -0.49);

	owner.getCtrlrLog().addListener (this);

	inMon->setFont ( Font(owner.getFontManager().getDefaultMonoFontName(), 12, Font::plain) );
	inMon->setColour (CodeEditorComponent::backgroundColourId, Colour(0xffb3ffac));
	outMon->setFont ( Font(owner.getFontManager().getDefaultMonoFontName(), 12, Font::plain) );
	outMon->setColour (CodeEditorComponent::backgroundColourId, Colour(0xffffacac));

    setSize (500, 400);
}

CtrlrMIDIMon::~CtrlrMIDIMon()
{
	owner.getCtrlrLog().removeListener (this);
    deleteAndZero (resizer);
    deleteAndZero (outMon);
    deleteAndZero (inMon);
}

void CtrlrMIDIMon::paint (Graphics& g)
{
}

void CtrlrMIDIMon::resized()
{
    resizer->setBounds (0, proportionOfHeight (0.4900f), getWidth() - 0, proportionOfHeight (0.0100f));
    outMon->setBounds (0, 0, getWidth() - 0, proportionOfHeight (0.4900f));
    inMon->setBounds (0, proportionOfHeight (0.5000f), getWidth() - 0, proportionOfHeight (0.4900f));
	Component* comps[] = { outMon, resizer, inMon  };
 	layoutManager.layOutComponents (comps, 3, 0, 0, getWidth(), getHeight(), true, true);
}

void CtrlrMIDIMon::messageLogged (CtrlrLog::CtrlrLogMessage _message)
{
	if (!isVisible())
		return;

	CtrlrLog::CtrlrLogMessage message = _message;

	if (message.level == CtrlrLog::MidiIn)
	{
		if (inputDocument.getAllContent().length() > (int)owner.getProperty(Ids::ctrlrMidiMonInputBufferSize))
			inputDocument.replaceAllContent("");

		inMon->insertTextAtCaret (CtrlrLog::formatMessage(message, false, true) + "\n");
	}

	if (message.level == CtrlrLog::MidiOut)
	{
		if (outputDocument.getAllContent().length() > (int)owner.getProperty(Ids::ctrlrMidiMonOutputBufferSize))
			outputDocument.replaceAllContent("");

		outMon->insertTextAtCaret (CtrlrLog::formatMessage(message, false, true) + "\n");
	}
}

StringArray CtrlrMIDIMon::getMenuBarNames()
{
	const char* const names[] = { "File", "View", "Filter", nullptr };
	return StringArray (names);
}

PopupMenu CtrlrMIDIMon::getMenuForIndex(int topLevelMenuIndex, const String& menuName)
{
    PopupMenu menu;
    int opts = (int)owner.getProperty(Ids::ctrlrLogOptions);
    int filters = (int)owner.getProperty(Ids::ctrlrMidiFilters);

    if (topLevelMenuIndex == 0)
    {
        menu.addItem(1, "Close");
    }
    else if (topLevelMenuIndex == 1)
    {
        // Existing log options...
        menu.addItem(12, "Show name", true, getBitOption(opts, midiLogName));
        // ... (rest of your existing items)
    }
    else if (topLevelMenuIndex == 2)
    {
        menu.addSectionHeader("Active filters");

        // We add 10000 to the enum value to create a unique Menu ID
        menu.addItem(10000 + Filter_NoteOn, "Note On", true, getBitOption(filters, Filter_NoteOn));
        menu.addItem(10000 + Filter_NoteOff, "Note Off", true, getBitOption(filters, Filter_NoteOff));
        menu.addItem(10000 + Filter_AftertouchPoly, "Aftertouch (Poly)", true, getBitOption(filters, Filter_AftertouchPoly));
        menu.addItem(10000 + Filter_Control, "Control", true, getBitOption(filters, Filter_Control));
        menu.addItem(10000 + Filter_Program, "Program", true, getBitOption(filters, Filter_Program));
        menu.addItem(10000 + Filter_Sysex, "Sysex", true, getBitOption(filters, Filter_Sysex));
        menu.addItem(10000 + Filter_ChannelPressure, "Channel Pressure", true, getBitOption(filters, Filter_ChannelPressure));
        menu.addItem(10000 + Filter_PitchWheel, "Pitch Wheel", true, getBitOption(filters, Filter_PitchWheel));
        menu.addItem(10000 + Filter_ActiveSense, "Active Sense", true, getBitOption(filters, Filter_ActiveSense));
    }

    return menu;
}

void CtrlrMIDIMon::menuItemSelected(int menuItemID, int topLevelMenuIndex)
{
    if (topLevelMenuIndex == 1)
    {
        int opts = (int)owner.getProperty(Ids::ctrlrLogOptions);
        // The original code used -10 as the offset
        int bitToFlip = menuItemID - 10;
        setBitOption(opts, bitToFlip, !getBitOption(opts, bitToFlip));
        owner.setProperty(Ids::ctrlrLogOptions, opts);
    }
    else if (topLevelMenuIndex == 2)
    {
        int filters = (int)owner.getProperty(Ids::ctrlrMidiFilters);

        // Subtract our 10000 offset to get the original bit flag
        int bitToFlip = menuItemID - 10000;

        // Toggle the bit
        setBitOption(filters, bitToFlip, !getBitOption(filters, bitToFlip));

        // Save back to the ValueTree
        owner.setProperty(Ids::ctrlrMidiFilters, filters);
    }
}