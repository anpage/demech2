#include "shellglobals.h"

#include "audiosubsystem.h"
#include "decomp.h"
#include "difficultyconfig.h"
#include "font.h"
#include "keyboardinput.h"
#include "mousestate.h"
#include "palettecolor.h"
#include "pilotrecord.h"
#include "projectarchive.h"
#include "soundconfig.h"
#include "tmpackdatabase.h"
#include "types.h"
#include "videodriver.h"

// The shell's global state. The original links this data as an object of its own (or as
// popuppicture.cpp's data, which has none otherwise), between page.cpp and brightness.c:
// its globals, then the rank and clan names they point to; the pilot roster is its .bss.

// GLOBAL: MW2SHELL 0x100711f8
// GLOBAL: MW2SHELLGBL 0x1006b7b8
KeyboardInput* g_keyboardInput = NULL;

// GLOBAL: MW2SHELL 0x100711fc
// GLOBAL: MW2SHELLGBL 0x1006b7bc
AudioSubsystem* g_audioSubsystem = NULL;

// Database item 0x19. ShellMain loads it and passes it to MouseState, which never reads it.
// Confirmed as the cursor's image.
// It was used in the DOS shell, but goes unused in the Win95 version.
// GLOBAL: MW2SHELL 0x10071200
// GLOBAL: MW2SHELLGBL 0x1006b7c0
void* g_cursorShape = NULL;

// GLOBAL: MW2SHELL 0x10071204
// GLOBAL: MW2SHELLGBL 0x1006b7c4
MouseState* g_mouseState = NULL;

// GLOBAL: MW2SHELL 0x10071208
// GLOBAL: MW2SHELLGBL 0x1006b7c8
VideoDriver* g_videoDriver = NULL;

// The shell's fonts, loaded by ShellMain from the database. ShellMain loads item 0x1a into
// g_textFont, then points g_defaultFont, g_textFont and g_archiveFont at g_bodyFont (item 0x20),
// so those four draw in the same typeface; the first item 0x1a font is leaked.
// The body text: most likely Eurostile Regular or Square 721 Roman.
// GLOBAL: MW2SHELL 0x1007120c
// GLOBAL: MW2SHELLGBL 0x1006b7cc
Font* g_defaultFont = NULL;

// GLOBAL: MW2SHELL 0x10071210
// GLOBAL: MW2SHELLGBL 0x1006b7d0
Font* g_textFont = NULL;

// Titles and headings (item 0x1b): Helvetica Bold.
// GLOBAL: MW2SHELL 0x10071214
// GLOBAL: MW2SHELLGBL 0x1006b7d4
Font* g_titleFont = NULL;

// The menu buttons (item 0x1c): Bank Gothic Bold. ButtonMenu always uses it.
// GLOBAL: MW2SHELL 0x10071218
// GLOBAL: MW2SHELLGBL 0x1006b7d8
Font* g_buttonFont = NULL;

// Items 0x1e and 0x1f: loaded, never used, so they keep their placeholders.
// GLOBAL: MW2SHELL 0x1007121c
// GLOBAL: MW2SHELLGBL 0x1006b7dc
Font* g_unk0x1007121c = NULL;

// GLOBAL: MW2SHELL 0x10071220
// GLOBAL: MW2SHELLGBL 0x1006b7e0
Font* g_unk0x10071220 = NULL;

// The archive reader's font, in the archive, the briefing and the debriefing.
// GLOBAL: MW2SHELL 0x10071224
// GLOBAL: MW2SHELLGBL 0x1006b7e4
Font* g_archiveFont = NULL;

// Item 0x20, the body text font the others alias.
// GLOBAL: MW2SHELL 0x10071228
// GLOBAL: MW2SHELLGBL 0x1006b7e8
Font* g_bodyFont = NULL;

// GLOBAL: MW2SHELL 0x1007122c
// GLOBAL: MW2SHELLGBL 0x1006b7ec
TMPackDataBase* g_mw2Database = NULL;

#ifdef MW2SHELL_SOUND_DATABASE
// The sound database (g_soundDatabaseName) the mission screen and the debriefing take the
// missions' sounds from.
// GLOBAL: MW2SHELLGBL 0x1006b7f0
TMPackDataBase* g_soundDatabase = NULL;
#endif

// GLOBAL: MW2SHELL 0x10071230
// GLOBAL: MW2SHELLGBL 0x1006b7f4
ProjectArchive* g_projectArchive = NULL;

// GLOBAL: MW2SHELL 0x10071234
// GLOBAL: MW2SHELLGBL 0x1006b7f8
MechS32 g_midiAudio = 1;

// GLOBAL: MW2SHELL 0x10071238
// GLOBAL: MW2SHELLGBL 0x1006b7fc
MechS32 g_digitalAudio = 1;

// Cleared with the audio flags when there is no command line; nothing reads it.
// GLOBAL: MW2SHELL 0x1007123c
// GLOBAL: MW2SHELLGBL 0x1006b800
MechS32 g_unk0x1007123c = 1;

// Cleared when the shell runs without a command line, outside MECH2.EXE: LAUNCH then skips the
// simulator (ShellWindowProc posts the result message straight away) and the mouse shows its
// position.
// GLOBAL: MW2SHELL 0x10071240
// GLOBAL: MW2SHELLGBL 0x1006b804
MechS32 g_runSim = 1;

// The flags the shell opens Smacker movies with.
// GLOBAL: MW2SHELL 0x10071248
// GLOBAL: MW2SHELLGBL 0x1006b80c
MechU32 g_movieOpenFlags = 0;

#ifdef MW2SHELL_VIDEO_CHAINS
// Set when the player ended a full-screen video; the video chains read it.
// GLOBAL: MW2SHELLGBL 0x1006b810
MechS32 g_unk0x1006b810 = 0;
#endif

// GLOBAL: MW2SHELL 0x1007124c
// GLOBAL: MW2SHELLGBL 0x1006b814
MechU8 g_drawFmv = 0;

#ifdef MW2SHELL_MISSION_SCREEN
// Set when the pilot roster opened the mission screen on a mission of its list: leaving the
// screen returns to the roster, and the pilot's record isn't saved.
// GLOBAL: MW2SHELLGBL 0x1006b818
MechU8 g_missionFromRoster = FALSE;
#endif

// GLOBAL: MW2SHELL 0x10071250
// GLOBAL: MW2SHELLGBL 0x1006b81c
MechChar g_dataDrivePath[4] = "A:\\";

// The pilot roster clamps rank + 1 and rank + 2 to index 9: the NULL after Khan.
// GLOBAL: MW2SHELL 0x10071258
// GLOBAL: MW2SHELLGBL 0x1006b820
MechChar* g_rankNames[10] = {
#ifdef MW2SHELL_CADET_RANK
	"Cadet",
	"Mechwarrior",
	"Star Commander",
	"Nova Commander",
	"Star Captain",
	"Nova Captain",
	"Star Colonel",
	"Nova Colonel",
	"Galaxy Commander",
	NULL,
#else
	"Mechwarrior",
	"Star Commander",
	"Nova Commander",
	"Star Captain",
	"Nova Captain",
	"Star Colonel",
	"Nova Colonel",
	"Galaxy Commander",
	"Khan",
	NULL,
#endif
};

// GLOBAL: MW2SHELL 0x10071280
// GLOBAL: MW2SHELLGBL 0x1006b848
MechChar* g_clanNames[6] = {"Wolf", "Jade Falcon", "Ghost Bear", "Smoke Jaguar", "Nova Cat", "Steel Vipers"};

// The song of each shell message from c_msgBriefing (0x406) up, per campaign (PlayMidiSong): a
// database item (plus the base), 0 to keep the current one, 0x20000000 to stop the music.
// 0x10000000 restarts the song. The Trials of Grievance's...
#ifdef MW2SHELL_GBL_SONGS
// GLOBAL: MW2SHELLGBL 0x1006b860
MechS32 g_trialsSongs[18] =
	{0, 0, 0, 0, 0x20000000, 0, 0, 0, 0x20000000, 0, 0x20000000, 0, 0, 0, 0, 0x20000000, 0x20000000, 0};
#else
// GLOBAL: MW2SHELL 0x10071298
MechS32 g_trialsSongs[18] =
	{0x23, 0, 0, 0, 0x20000000, 0, 0, 0x23, 0x20000000, 0x23, 0x20000000, 0, 0, 0x23, 0, 0x20000000, 0x20000000, 0};
#endif

// ...Wolf's...
#ifdef MW2SHELL_GBL_SONGS
// GLOBAL: MW2SHELLGBL 0x1006b8a8
MechS32 g_wolfSongs[18] =
	{0, 0, 0, 0, 0x20000000, 0, 0, 0, 0x20000000, 0, 0x20000000, 0, 0, 0, 0, 0x20000000, 0x20000000, 0};
#else
// GLOBAL: MW2SHELL 0x100712e0
MechS32 g_wolfSongs[18] = {
	0x25,
	0x24,
	0,
	0,
	0x20000000,
	0x24,
	0,
	0x23,
	0x20000000,
	0x25,
	0x20000000,
	0x25,
	0x24,
	0x25,
	0x26,
	0x20000000,
	0x20000000,
	0
};
#endif

// ...and Jade Falcon's.
#ifdef MW2SHELL_GBL_SONGS
// GLOBAL: MW2SHELLGBL 0x1006b8f0
MechS32 g_jadeFalconSongs[18] = {
	0x2a,
	0x29,
	0,
	0,
	0x20000000,
	0x29,
	0,
	0x25,
	0x20000000,
	0x2a,
	0x20000000,
	0x2a,
	0x29,
	0x2a,
	0x2b,
	0x20000000,
	0x20000000,
	0
};
#else
// GLOBAL: MW2SHELL 0x10071328
MechS32 g_jadeFalconSongs[18] = {
	0x28,
	0x27,
	0,
	0,
	0x20000000,
	0x27,
	0,
	0x23,
	0x20000000,
	0x28,
	0x20000000,
	0x28,
	0x27,
	0x28,
	0x29,
	0x20000000,
	0x20000000,
	0
};
#endif

// GLOBAL: MW2SHELL 0x10071370
// GLOBAL: MW2SHELLGBL 0x1006b938
PilotRecord* g_currentPilot = NULL;

// Set when a new pilot is registered, for the clan hall's welcome (g_welcomeSound).
// GLOBAL: MW2SHELL 0x10071374
// GLOBAL: MW2SHELLGBL 0x1006b93c
MechS32 g_newPilotRegistered = 0;

#ifdef MW2SHELL_PAGE_SHARED_SOUND
// Nothing refers to it.
// GLOBAL: MW2SHELLGBL 0x1006b940
undefined4 g_unk0x1006b940 = 0;

// The typing sound of the current screen's pages (Page::Page), which each screen loads.
// GLOBAL: MW2SHELLGBL 0x1006b944
AudioSample* g_pageSound = NULL;
#endif

// The palette the leaderboard, credits and cockpit controls screens, which load palettes of
// their own, restore on exit.
// GLOBAL: MW2SHELL 0x10071378
// GLOBAL: MW2SHELLGBL 0x1006b948
PaletteColor g_savedScreenPalette[0x100] = {0};

// The sound settings (MW2SND.CFG).
#ifdef MW2SHELL_SOUND_CONFIG_UNK0X3C
// GLOBAL: MW2SHELLGBL 0x1006bc48
SoundConfig g_soundConfig = {0x10000, 0x10000, 0x10000, 0x10000, 0xf, 1, 1, 1, 1, 1, 8, {0}, 1};
#else
// GLOBAL: MW2SHELL 0x10071678
SoundConfig g_soundConfig = {0x10000, 0x10000, 0x10000, 0x10000, 0xf, 1, 1, 1, 1, 1, 8, {0}};
#endif

// The difficulty settings (MW2DIF.CFG).
// GLOBAL: MW2SHELL 0x100716b8
// GLOBAL: MW2SHELLGBL 0x1006bc88
DifficultyConfig g_difficultyConfig = {0, 0, 1, 1, 1, 1, {0, 0, 0, 1}};

#ifdef MW2SHELL_CHEAT_CALLSIGNS
// The callsigns that cheat, each character XORed with 7 until DecodeCheatCallsigns runs. Nothing
// reads the ninth entry.
// GLOBAL: MW2SHELLGBL 0x1006bca0
MechChar* g_cheatCallsigns[9] =
	{"CHHJTCF", "KHQBDUFAS", "UQPNICHP", "NJJHUSFK", "SHKLBNI", "PNCHP", "KNSSKB@R^", "SOBPFSDOBU"};
#endif

// GLOBAL: MW2SHELL 0x100946d0
// GLOBAL: MW2SHELLGBL 0x10094fc0
PilotRecord g_pilotRoster[20];
