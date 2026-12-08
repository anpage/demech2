#include "archivereader.h"

#include "audiosample.h"
#include "buttonmenu.h"
#include "collection.h"
#include "decomp.h"
#include "font.h"
#include "keyboardinput.h"
#include "mainmenubutton.h"
#include "menudata.h"
#include "menuscreen.h"
#include "mousestate.h"
#include "page.h"
#include "refreshmode.h"
#include "shellglobals.h"
#include "shellmain.h"
#include "stringutil.h"
#include "textglyph.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "videodriver.h"
#include "windowstate.h"

#ifdef MW2SHELL_MISSION_SCREEN
#include "audiosubsystem.h"
#include "mechbay.h"
#include "mechchassis.h"
#include "missionrecord.h"
#include "pilotrecord.h"
#include "soundconfig.h"
#include "video.h"
#endif

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <windows.h>

DECOMP_SIZE_ASSERT(ArchiveReader, 0x1b9)
DECOMP_SIZE_ASSERT(ArchiveReader::Topic, 0x06)

#ifdef MW2SHELL_MISSION_SCREEN
// Ghost Bear's Legacy's mission screen takes the place of 31st Century Combat's archive screen:
// the mission's briefing video, its stars and mechs, and before it the mission's videos played
// full screen. It opens an archive reader on the mission's text.

// GBL's messages that 31st Century Combat doesn't have.
enum {
	c_msgMissionScreen = 0x40b, // GBL's use of 31st Century Combat's c_msgArchive
	c_msgMissionVideos = 0x418
};

// SIZE 0x08
// A mech's name on the mission screen (missionui.cpp's MechNameTag).
struct MechNameTag {
	TextGlyph* m_glyph; // 0x00
	MechS32 m_type;     // 0x04 — an index into g_mechChassis, negative for none, -50 for the mech lab
};

DECOMP_SIZE_ASSERT(MechNameTag, 0x08)

// Database item 103, as in 31st Century Combat's archive: started when the mission screen opens,
// and again once a long entry's text has been read.
// GLOBAL: MW2SHELLGBL 0x10060ae4
AudioSample* g_archiveSound = NULL;

// The mission whose record the mission screen shows: the pilot's next, or the one the roster's
// mission list chose.
// GLOBAL: MW2SHELLGBL 0x10060af0
MechS32 g_missionScreenIndex = -1;

// Whether the exit, next page and previous page arrows (videos 0x1d, 0x1b and 0x1f) are showing.
// GLOBAL: MW2SHELLGBL 0x10060af8
MechU8 g_exitArrowShown = TRUE;

// GLOBAL: MW2SHELLGBL 0x10060afc
MechU8 g_nextPageArrowShown = TRUE;

// GLOBAL: MW2SHELLGBL 0x10060b00
MechU8 g_prevPageArrowShown = TRUE;

// The archive reader the mission screen opens on the mission's text.
// GLOBAL: MW2SHELLGBL 0x10060b04
ArchiveReader* g_missionArchiveReader = NULL;

// The video of the mission's first list playing, -1 before the first.
// GLOBAL: MW2SHELLGBL 0x10060b1c
MechS32 g_missionVideoIndex = -1;

// Set when a reader closes: the next one starts the arrows' videos again.
// GLOBAL: MW2SHELLGBL 0x10060b20
MechS32 g_startArrowVideos = 1;
#else
// GLOBAL: MW2SHELL 0x100665f8
ArchiveReader* g_archiveReader = NULL;

// The message to post when the archive is left.
// GLOBAL: MW2SHELL 0x100665fc
WPARAM g_archiveReturnMessage = 0;

// Database item 103: started when the archive opens, and again once a long entry's text has
// been read.
// GLOBAL: MW2SHELL 0x10066600
AudioSample* g_archiveSound = NULL;

#endif

// The text of the entry being loaded.
// GLOBAL: MW2SHELL 0x1007ce10
MechChar g_archiveText[0x10000];

// The entry's title, the topic link names and the text line being read.
// GLOBAL: MW2SHELL 0x1008ce10
MechChar g_archiveTitle[0x200];

// GLOBAL: MW2SHELL 0x1008d010
MechChar g_archiveTopicName[0x200];

// The link buttons of PrevPage and NextPage.
// GLOBAL: MW2SHELL 0x1008d210
// GLOBAL: MW2SHELLGBL 0x1008e720
MainMenuButton g_prevPageLinkButton;

// GLOBAL: MW2SHELL 0x1008d230
// GLOBAL: MW2SHELLGBL 0x1008e740
MainMenuButton g_nextPageLinkButton;

// The line ReadDBItemLine reads, which has no limit. 0x400 bytes: the Matrox edition's shell has
// another global right after them (1.1 has eight more bytes before the next object's data).
// GLOBAL: MW2SHELL 0x1008d250
MechChar g_archiveLine[0x400];

#ifdef MW2SHELL_MISSION_SCREEN
void MissionVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32);

// Shows the name of mech type p_type at (p_left, p_top), replacing the tag's previous glyph.
// FUNCTION: MW2SHELLGBL 0x10003960
void ShowMissionMechName(MechNameTag* p_tag, MechS32 p_type, MechS32 p_left, MechS32 p_top, undefined* p_colors)
{
	p_tag->m_type = p_type;
	if (p_tag->m_glyph) {
		delete p_tag->m_glyph;
	}

	if (p_type == -50) {
		p_tag->m_glyph = g_textFont->AddText(p_left, p_top, " MECH LAB      ", p_colors);
	}
	else {
		p_tag->m_glyph = g_textFont->AddText(
			p_left,
			p_top,
			p_type >= 0 ? g_mechChassis[p_tag->m_type].m_name : (MechChar*) "None              ",
			p_colors
		);
	}
}

// STUB: MW2SHELLGBL 0x10003a37
void DrawMissionScreen(TMPackDataBase*, MechChar**, MechS32, MechU8*, WPARAM)
{
	STUB(0x10003a37);
}

// FUNCTION: MW2SHELLGBL 0x100047fe
void FUN_100047fe()
{
	if (g_missionArchiveReader) {
		delete g_missionArchiveReader;
		g_missionArchiveReader = NULL;
	}
}

// STUB: MW2SHELLGBL 0x1000485e
void MissionScreenCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32)
{
	STUB(0x1000485e);
}

// Plays the current mission's first list of videos full screen, one after the other.
// FUNCTION: MW2SHELLGBL 0x10005e47
void StartMissionVideos()
{
	RegisterScreenFunction(MissionVideosCallback);
	if (g_missionVideoIndex == -1) {
		g_unk0x1006b810 = 0;
	}
}

// Starts the list's next video once the last is over; when the list is done or the player ended a
// video, goes on to the simulator. With the sound config's m_unk0x3c clear, only the "mraid" and
// "mend" videos play.
// FUNCTION: MW2SHELLGBL 0x10005e7b
void MissionVideosCallback(TMPackDataBase*, MechS32*, MechU8*, MechChar**, MechS32 p_msg)
{
	MechS32 count;

	if (p_msg != c_msgScreenFrame) {
		goto done;
	}

	count = g_missionRecords[g_currentPilot->m_mission].m_videos[0].m_count;
	if (!IsVideoPlaying(0) && ++g_missionVideoIndex < count && !g_unk0x1006b810 &&
		(g_soundConfig.m_unk0x3c ||
		 !strcmp(
			 g_missionRecords[g_currentPilot->m_mission].m_videos[0].m_videos[g_missionVideoIndex].m_name,
			 "mraid"
		 ) ||
		 !strcmp(
			 g_missionRecords[g_currentPilot->m_mission].m_videos[0].m_videos[g_missionVideoIndex].m_name,
			 "mend"
		 ))) {
		g_audioSubsystem->StopMidiSequence();
		PlayFullscreenVideo(
			g_missionRecords[g_currentPilot->m_mission].m_videos[0].m_videos[g_missionVideoIndex].m_name,
			c_msgMissionVideos,
			c_msgMissionScreen
		);
	}
	else {
		p_msg = c_msgLaunchSim;
	}

done:
	if (p_msg != c_msgScreenFrame) {
		g_unk0x1006b810 = 0;
		CloseVideo(0);
		g_audioSubsystem->StopMidiSequence();
		g_missionVideoIndex = -1;
		UnregisterScreenFunction(MissionVideosCallback);
		PostMessage(g_gameWindow, p_msg, c_msgMissionVideos, 0);
	}
}
#else
void ArchiveCallback(TMPackDataBase*, MechS32*, MechU8*, char**, MechS32 p_msg);

// Opens the clan hall archive of a campaign.
// FUNCTION: MW2SHELL 0x10029010
void DrawArchive(TMPackDataBase* p_database, MechS32 p_campaign, WPARAM p_wParam)
{
	void* audioData;
	MechS32 audioSize;

	g_videoDriver->LoadBackground(p_database, g_archiveScreens[p_campaign].m_picture);
	p_database->GetDBItem(103, &audioData, &audioSize);
	g_archiveSound = new AudioSample(g_audioSubsystem, audioData, audioSize);
	g_archiveSound->SetVolume(0x32);
	g_archiveSound->Start();

	g_archiveReader = new ArchiveReader(
		g_archiveNames[p_campaign],
		g_archiveFont,
		1,
		TRUE,
		NULL,
		NULL,
		g_archiveScreens[p_campaign].m_buttons,
		1
	);
	g_archiveReturnMessage = p_wParam;
	RegisterScreenFunction(ArchiveCallback);
}

// FUNCTION: MW2SHELL 0x10029181
void ArchiveCallback(TMPackDataBase*, MechS32*, MechU8*, char**, MechS32 p_msg)
{
	if (p_msg == c_msgScreenFrame) {
		p_msg = g_archiveReader->Run();
	}

	if (p_msg != c_msgArchive) {
		delete g_archiveReader;
		g_archiveReader = NULL;
		delete g_archiveSound;
		g_archiveSound = NULL;

		if (p_msg == c_msgQuit) {
			PostMessage(g_gameWindow, c_msgQuit, c_msgArchive, 0);
		}
		else if (p_msg == c_msgReaderBack || p_msg == c_msgReaderExit) {
			PostMessage(g_gameWindow, g_archiveReturnMessage, c_msgArchive, 0);
		}
		else {
			PostMessage(g_gameWindow, p_msg, c_msgArchive, 0);
		}
		UnregisterScreenFunction(ArchiveCallback);
	}
}
#endif

// FUNCTION: MW2SHELL 0x100292c2
// FUNCTION: MW2SHELLGBL 0x1000601a
void ArchiveReader::AddTopic(MechS16 p_entry, MechS32 p_index)
{
	Topic* topic = NULL;

	topic = (Topic*) HeapAlloc(g_primaryHeap, HEAP_NO_SERIALIZE, sizeof(Topic));
	topic->m_id = p_index + c_buttonTopic;
	topic->m_entry = p_entry;
	ExpandCollection(m_topics, topic);
}

// Clears the screen's glyphs, without deleting them.
// FUNCTION: MW2SHELL 0x1002931d
// FUNCTION: MW2SHELLGBL 0x10006075
void ArchiveReader::ClearGlyphs()
{
	g_videoDriver->ClearGlyphs(FALSE);
}

// FUNCTION: MW2SHELL 0x10029340
// FUNCTION: MW2SHELLGBL 0x10006098
void ArchiveReader::FirstPage()
{
	Page* page = NULL;

	if (m_pages->m_count == 1) {
		m_menu->RemoveButton(c_buttonNextPage);
	}

	if (m_page > 0 && m_page < m_pages->m_count) {
		page = (Page*) CollectionGet(m_pages, m_page);
		page->Hide();
		if (m_database) {
			m_menu->RemoveButtonsFrom(c_buttonTopic);
		}
	}

	m_page = 0;
	PrevPage();
}

// FUNCTION: MW2SHELL 0x100293fc
// FUNCTION: MW2SHELLGBL 0x10006154
void ArchiveReader::PrevPage()
{
	Page* page = NULL;
	undefined4 unused = 0;
	Page::Link* link = NULL;
	MainMenuButton* button = &g_prevPageLinkButton;
	MechS32 i;

	button->m_textPos.x = 0;
	button->m_textPos.y = 0;
	button->m_text = AllocateString("");

	if (m_pages->m_count == 1) {
		m_menu->RemoveButton(c_buttonNextPage);
#ifdef MW2SHELL_MISSION_SCREEN
		SetVideoFlags(0x1b, 0x20, 0x20);
		g_nextPageArrowShown = FALSE;
#endif
	}

	if (m_page > 0 && m_page < m_pages->m_count) {
		page = (Page*) CollectionGet(m_pages, m_page);
		page->Hide();
		if (m_database) {
			m_menu->RemoveButtonsFrom(c_buttonTopic);
		}
	}

	m_page--;
	if (m_page < 0) {
		m_page = 0;
	}

	if (m_page == 0) {
		m_menu->RemoveButton(c_buttonPrevPage);
#ifdef MW2SHELL_MISSION_SCREEN
		SetVideoFlags(0x1f, 0x20, 0x20);
		g_prevPageArrowShown = FALSE;
#endif
		if (m_titleGlyph) {
			delete m_titleGlyph;
		}
		m_titleGlyph = g_titleFont->AddText(0x140, 0x32, m_title, NULL);
	}

	if (m_page < m_pages->m_count && m_pages->m_count > 1) {
		m_menu->RemoveButton(c_buttonNextPage);
		m_menu->AddButton(m_buttons[c_buttonNextPage], c_buttonNextPage, m_menu->m_drawRect);
#ifdef MW2SHELL_MISSION_SCREEN
		ShowVideo(0x1b);
		g_nextPageArrowShown = TRUE;
#endif
	}

	if (m_pages->m_count > 0) {
		m_currentPage = (Page*) CollectionGet(m_pages, m_page);
		for (i = 0; i < m_currentPage->m_links->m_count; i++) {
			link = (Page::Link*) CollectionGet(m_currentPage->m_links, i);
			button->m_left = link->m_left;
			button->m_top = link->m_top;
			button->m_right = link->m_right;
			button->m_bottom = link->m_bottom;
			m_menu->AddButton(g_prevPageLinkButton, link->m_id + c_buttonTopic, m_menu->m_drawRect);
		}
		m_currentPage->Restart();
	}
}

// FUNCTION: MW2SHELL 0x100296df
// FUNCTION: MW2SHELLGBL 0x10006472
void ArchiveReader::NextPage()
{
	Page* page = NULL;
	MainMenuButton* button = &g_nextPageLinkButton;
	MechS32 i;
	Page::Link* link;

	button->m_textPos.x = 0;
	button->m_textPos.y = 0;
	button->m_text = AllocateString("");

	if (m_page >= 0 && m_page < m_pages->m_count - 1) {
		page = (Page*) CollectionGet(m_pages, m_page);
		page->Hide();
		if (m_database) {
			m_menu->RemoveButtonsFrom(c_buttonTopic);
		}
	}

	m_page++;
	if (m_page >= m_pages->m_count) {
		m_page = m_pages->m_count - 1;
	}

	if (m_page == m_pages->m_count - 1) {
		m_menu->RemoveButton(c_buttonNextPage);
#ifdef MW2SHELL_MISSION_SCREEN
		SetVideoFlags(0x1b, 0x20, 0x20);
		g_nextPageArrowShown = FALSE;
#endif
	}

	if (m_page > 0) {
		m_menu->RemoveButton(c_buttonPrevPage);
		m_menu->AddButton(m_buttons[c_buttonPrevPage], c_buttonPrevPage, m_menu->m_drawRect);
#ifdef MW2SHELL_MISSION_SCREEN
		ShowVideo(0x1f);
		g_prevPageArrowShown = TRUE;
#endif
	}

	m_currentPage = (Page*) CollectionGet(m_pages, m_page);
	for (i = 0; i < m_currentPage->m_links->m_count; i++) {
		link = (Page::Link*) CollectionGet(m_currentPage->m_links, i);
		button->m_left = link->m_left;
		button->m_top = link->m_top;
		button->m_right = link->m_right;
		button->m_bottom = link->m_bottom;
		m_menu->AddButton(g_nextPageLinkButton, link->m_id + c_buttonTopic, m_menu->m_drawRect);
	}
	m_currentPage->Restart();
}

// Follows a topic link: opens its entry in a child reader.
#ifdef MW2SHELL_ARCHIVE_TOPIC_RUN
// FUNCTION: MW2SHELLGBL 0x100066d7
MechS32 ArchiveReader::OpenTopic(MechS32 p_id)
{
	ArchiveReader* child = NULL;
	Page* page = NULL;
	Topic* topic = NULL;
	undefined4 unused = 0;
	MechS32 i;
	MechS32 result;

	page = (Page*) CollectionGet(m_pages, m_page);
	page->Hide();

	for (i = 0; i < m_topics->m_count; i++) {
		topic = (Topic*) CollectionGet(m_topics, i);
		if (topic->m_id == p_id) {
			if (m_titleGlyph) {
				delete m_titleGlyph;
				m_titleGlyph = NULL;
			}

			child =
				new ArchiveReader(m_title, g_archiveFont, topic->m_entry, FALSE, m_database, NULL, m_buttons, m_count);
			do {
				result = child->Run();
				if (result == c_msgReaderBack) {
					delete child;
					return c_msgArchive;
				}
			} while (result == c_msgArchive);

			delete child;
			return result;
		}
	}

	return c_msgReaderBack;
}
#else
// FUNCTION: MW2SHELL 0x1002991e
void ArchiveReader::OpenTopic(MechS32 p_id)
{
	Page* page = NULL;
	Topic* topic = NULL;
	undefined4 unused = 0;
	MechS32 i;

	page = (Page*) CollectionGet(m_pages, m_page);
	page->Hide();

	for (i = 0; i < m_topics->m_count; i++) {
		topic = (Topic*) CollectionGet(m_topics, i);
		if (topic->m_id == p_id) {
			if (m_titleGlyph) {
				delete m_titleGlyph;
				m_titleGlyph = NULL;
			}

			m_child =
				new ArchiveReader(m_title, g_archiveFont, topic->m_entry, FALSE, m_database, NULL, m_buttons, m_count);
			break;
		}
	}

	if (m_topics->m_count == i) {
		m_child = NULL;
	}
}
#endif

// Returns c_msgArchive while the reader stays open.
#ifdef MW2SHELL_MISSION_SCREEN
// The arrows are pairs of videos, each with its lit take: previous page 0x1f and 0x1e, exit 0x1d
// and 0x1c, next page 0x1b and 0x1a. The lit one shows while the mouse is over its button.
// FUNCTION: MW2SHELLGBL 0x1000691f
MechS32 ArchiveReader::Run()
{
	MechS32 button;

	if (g_startArrowVideos) {
		g_startArrowVideos = 0;
		g_exitArrowShown = TRUE;
		g_prevPageArrowShown = FALSE;
		PlayVideo(0x1f, "wgbam001", 0x74, 0x1b5, 0x44, 0);
		PlayVideo(0x1e, "wgbamg01", 0x74, 0x1b5, 0x44, 0);
		PlayVideo(0x1d, "wgbam002", 0x116, 0x1b5, 0x44, 0);
		PlayVideo(0x1c, "wgbamg02", 0x116, 0x1b5, 0x44, 0);
		PlayVideo(0x1b, "wgbam003", 0x1b4, 0x1b5, 0x44, 0);
		PlayVideo(0x1a, "wgbamg03", 0x1b4, 0x1b5, 0x44, 0);
		ShowVideo(0x1d);
		if (g_nextPageArrowShown) {
			ShowVideo(0x1b);
		}
		else {
			SetVideoFlags(0x1b, 0x20, 0x20);
		}
		SetVideoFlags(0x1e, 0x20, 0x20);
		SetVideoFlags(0x1f, 0x20, 0x20);
		SetVideoFlags(0x1c, 0x20, 0x20);
		SetVideoFlags(0x1a, 0x20, 0x20);
	}

	if (m_currentPage) {
		m_currentPage->TypeStep();
	}

	if (!m_titleGlyph) {
		m_titleGlyph = g_titleFont->AddText(0x140, 0x32, m_title, NULL);
	}

	button = m_menu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	if (g_keyboardInput->m_key) {
		switch (g_keyboardInput->m_key) {
		case 0xc4:
			button = c_buttonPrevPage;
			g_mouseState->PressButton(0);
			break;
		case 0xc5:
			button = c_buttonNextPage;
			g_mouseState->PressButton(0);
			break;
		case 0xc2:
			button = c_buttonBack;
			g_mouseState->PressButton(0);
			break;
		default:
			break;
		}
	}

	UpdateVideos();
	switch (button) {
	case c_buttonExit:
		SetVideoFlags(0x1d, 0x20, 0x20);
		ShowVideo(0x1c);
		if (g_mouseState->GetLeftPressed() == 1) {
			g_startArrowVideos = 1;
			SetVideoFlags(0x1f, 0x40000000, 0x40000000);
			SetVideoFlags(0x1e, 0x40000000, 0x40000000);
			SetVideoFlags(0x1d, 0x40000000, 0x40000000);
			SetVideoFlags(0x1c, 0x40000000, 0x40000000);
			SetVideoFlags(0x1b, 0x40000000, 0x40000000);
			SetVideoFlags(0x1a, 0x40000000, 0x40000000);
			return c_msgReaderExit;
		}
		break;
	case c_buttonNextPage:
		SetVideoFlags(0x1b, 0x20, 0x20);
		ShowVideo(0x1a);
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		NextPage();
		break;
	case c_buttonPrevPage:
		SetVideoFlags(0x1f, 0x20, 0x20);
		ShowVideo(0x1e);
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		PrevPage();
		break;
	case c_buttonBack:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (m_page == 0) {
			return c_msgReaderBack;
		}
		else {
			FirstPage();
		}
		break;
	default:
		if (m_database) {
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			if (button != -1) {
				return OpenTopic(button);
			}
		}
		if (g_prevPageArrowShown) {
			ShowVideo(0x1f);
		}
		if (g_exitArrowShown) {
			ShowVideo(0x1d);
		}
		if (g_nextPageArrowShown) {
			ShowVideo(0x1b);
		}
		SetVideoFlags(0x1c, 0x20, 0x20);
		SetVideoFlags(0x1a, 0x20, 0x20);
		SetVideoFlags(0x1e, 0x20, 0x20);
		break;
	}

	return c_msgArchive;
}
#else
// FUNCTION: MW2SHELL 0x10029ade
MechS32 ArchiveReader::Run()
{
	MechS32 result;
	MechS32 button;

	if (m_child) {
		result = m_child->Run();
		if (result != c_msgArchive) {
			delete m_child;
			m_child = NULL;
		}

		return result == c_msgReaderBack ? c_msgArchive : result;
	}

	if (m_currentPage) {
		m_currentPage->TypeStep();
	}

	if (!m_titleGlyph) {
		m_titleGlyph = g_titleFont->AddText(0x140, 0x32, m_title, NULL);
	}

	button = m_menu->HitTest(g_mouseState->m_x, g_mouseState->m_y);
	if (g_keyboardInput->m_key) {
		switch (g_keyboardInput->m_key) {
		case 0xc4:
			button = c_buttonPrevPage;
			g_mouseState->PressButton(0);
			break;
		case 0xc5:
			button = c_buttonNextPage;
			g_mouseState->PressButton(0);
			break;
		case 0xc2:
			button = c_buttonBack;
			g_mouseState->PressButton(0);
			break;
		default:
			break;
		}
	}

	switch (button) {
	case c_buttonExit:
		if (g_mouseState->GetLeftPressed() == 1) {
			return c_msgReaderExit;
		}
		break;
	case c_buttonNextPage:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		NextPage();
		break;
	case c_buttonPrevPage:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		PrevPage();
		break;
	case c_buttonBack:
		if (g_mouseState->GetLeftPressed() != 1) {
			break;
		}
		if (m_page == 0) {
			return c_msgReaderBack;
		}
		else {
			FirstPage();
		}
		break;
	default:
		if (m_database) {
			if (g_mouseState->GetLeftPressed() != 1) {
				break;
			}
			if (button != -1) {
				OpenTopic(button);
			}
		}
		break;
	}

	return c_msgArchive;
}
#endif

// Moves an entry's offset past a string and its terminator.
#ifdef MW2SHELL_GBL
#define SKIP_STRING(p_offset, p_text) p_offset = p_offset + 1 + strlen(p_text)
#else
#define SKIP_STRING(p_offset, p_text) p_offset += (MechS32) strlen(p_text) + 1
#endif

// The 1.1 shell's reader polls the mouse while it loads an entry.
#ifdef MW2SHELL_ARCHIVE_TOPIC_RUN
#define LOAD_POLL_MOUSE()
#else
#define LOAD_POLL_MOUSE() g_mouseState->ReadMouseState()
#endif

// Reads an archive entry: a title command, then text, picture and topic commands up to the end
// command. The text is laid out into as many pages as it needs.
// FUNCTION: MW2SHELL 0x10029db5
void ArchiveReader::Load(MechS32 p_entry)
{
	Page* page;
	void* data;
	undefined4 unused;
	MechU8 soundStarted;
	MechS32 topics;
	MechS32 length;
	MechS32 offset;
	MechS16 command;
	MechS32 result;
	MechU8 picture;
	MechU8 unk0x2c;
	MechS16 topicEntry;
	MechS32 size;
	MechChar* text;
	MechChar* rest;
	MechS32 i;
	MechS32 wordLength;

	page = NULL;
	data = NULL;
	unused = 0;
	topics = 0;
	soundStarted = FALSE;
	topics = 0;
	length = 0;
	offset = 0;

	result = m_database->ReadDBItemData(p_entry, offset, &command, 2);
	offset += 2;
	if (result) {
		delete g_videoDriver;
		fprintf(stderr, "Could not access Archive DB entry\n");
		fflush(stderr);
		exit(1);
	}

	if (command != 0x100) {
		delete g_videoDriver;
		fprintf(stderr, "Cmd Title not found\n");
		fprintf(stderr, "Found: %d\n", command);
		fflush(stderr);
		exit(1);
	}

	result = m_database->ReadDBItemString(p_entry, offset, g_archiveTitle);
	SKIP_STRING(offset, g_archiveTitle);
	strcpy(m_title, "~");
	strcat(m_title, g_archiveTitle);

	command = -1;
	while (command != -0x100) {
		LOAD_POLL_MOUSE();
		result = m_database->ReadDBItemData(p_entry, offset, &command, 2);
		offset += 2;

		switch (command) {
		case 0x200:
			strcpy(g_archiveText, "");
			text = g_archiveText;
			do {
				result = m_database->ReadDBItemLine(p_entry, offset, g_archiveLine);
				LOAD_POLL_MOUSE();
				if (result != 2) {
					wordLength = strlen(g_archiveLine);
					length += wordLength;
					offset += (MechU32) (wordLength + 1);
					g_archiveLine[wordLength] = ' ';
					g_archiveLine[wordLength + 1] = '\0';
					if (!soundStarted && length >= 0x800) {
						g_archiveSound->Start();
						soundStarted = TRUE;
					}
					strcpy(text, g_archiveLine);
					text += wordLength;
				}
			} while (result != 2);
			offset++;

			m_colors[0] = 0xff;
			m_colors[1] = 5;
			for (i = 2; i < 0x100; i++) {
				m_colors[i] = i;
			}

			rest = NULL;
			do {
				if (page == NULL || rest != NULL) {
					page = new Page(m_font, g_videoDriver, m_colors, 0x58, 0x46, 0x1d2, 0xde);
					ExpandCollection(m_pages, page);
				}

				LOAD_POLL_MOUSE();
				if (rest != NULL) {
					rest = page->Layout(rest);
				}
				else {
					rest = page->Layout(g_archiveText);
				}
			} while (rest != NULL);
			page = NULL;
			break;
		case 0x400:
			result = m_database->ReadDBItemData(p_entry, offset, &topicEntry, 2);
			offset += 2;
			result = m_database->ReadDBItemString(p_entry, offset, g_archiveTopicName);
			SKIP_STRING(offset, g_archiveTopicName);
			AddTopic(topicEntry, topics++);
			break;
		case 0x300:
			result = m_database->ReadDBItemData(p_entry, offset, &picture, 1);
			offset++;
			result = m_database->ReadDBItemData(p_entry, offset, &unk0x2c, 1);
			offset++;
			result = m_database->GetDBItem(picture, &data, &size);
			if (page == NULL) {
				page = new Page(m_font, g_videoDriver, m_colors, 0x58, 0x46, 0x1d2, 0xde);
				ExpandCollection(m_pages, page);
			}
			page->SetBanner((undefined*) data, size);
			break;
		case -0x100:
			break;
		default:
			delete g_videoDriver;
			fprintf(stderr, "Unknown Archive Command Code\n");
			fflush(stderr);
			exit(1);
			break;
		}
	}
}

// FUNCTION: MW2SHELL 0x1002a490
// FUNCTION: MW2SHELLGBL 0x10007447
ArchiveReader::ArchiveReader(
	MechChar* p_name,
	Font* p_font,
	MechS32 p_entry,
	MechU8 p_ownsDatabase,
	TMPackDataBase* p_database,
	Collection* p_pages,
	MainMenuButton* p_buttons,
	MechS32 p_count
)
{
	MechS32 i;

	m_font = p_font;
	m_titleGlyph = NULL;
	m_currentPage = NULL;
	m_topics = NULL;
	m_titleGlyph = NULL;
	m_ownsDatabase = p_ownsDatabase;
	m_page = -1;
	strcpy(m_title, p_name);
	m_buttons = p_buttons;
	m_count = p_count;
#ifndef MW2SHELL_ARCHIVE_TOPIC_RUN
	m_child = NULL;
#endif
	CreateCollection(&m_pages, 10, NULL, 4, NULL);
	CreateCollection(&m_topics, 3, NULL, 4, NULL);
	ClearGlyphs();

	m_menu = new ButtonMenu(g_videoDriver, m_font, 0, m_buttons, p_count);
	m_menu->AddButton(p_buttons[c_buttonBack], c_buttonBack, m_menu->m_drawRect);

	if (m_ownsDatabase == TRUE) {
		m_database = new TMPackDataBase(m_title);
		if (m_database == NULL) {
			delete g_videoDriver;
			fprintf(stderr, "Could not open archive database\n");
			fflush(stderr);
			exit(1);
		}
	}
	else {
		m_database = p_database;
	}

	if (p_pages == NULL) {
		Load(p_entry);
	}
	else {
		for (i = 0; i < p_pages->m_count; i++) {
			ExpandCollection(m_pages, CollectionGet(p_pages, i));
		}
		m_page = 0;
	}

	PrevPage();
}

// FUNCTION: MW2SHELL 0x1002a7b0
// FUNCTION: MW2SHELLGBL 0x10007747
ArchiveReader::~ArchiveReader()
{
	MechS32 i;
	Page* page;

#ifndef MW2SHELL_ARCHIVE_TOPIC_RUN
	if (m_child) {
		delete m_child;
	}
#endif

	for (i = 0; i < m_pages->m_count; i++) {
		page = (Page*) CollectionGet(m_pages, i);
		page->Hide();
		if (m_database) {
			delete page;
		}
	}

	delete m_menu;
	if (m_ownsDatabase == TRUE && m_database) {
		delete m_database;
	}

	if (m_titleGlyph) {
		delete m_titleGlyph;
	}
}
