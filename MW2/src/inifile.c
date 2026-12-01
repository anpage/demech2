#include "inifile.h"

#include "decomp.h"
#include "types.h"

#include <ctype.h>
#include <stdio.h>
#include <string.h>

// Where FindIniSection found the section's entries in mw2.ini, or -1.
// GLOBAL: MW2 0x100ad46c
// GLOBAL: MW2GBL 0x100a0458
// GLOBAL: MW2PREMERCS 0x100bea8c
// GLOBAL: MW2MATROX 0x100a368c
// GLOBAL: MW23DFX 0x102593e0
// GLOBAL: MW2ATI 0x1018d6f0
// GLOBAL: MW2S3 0x100759bc
// GLOBAL: MW2POWERVR 0x101b8960
MechS32 g_iniSectionOffset = -1;

// GLOBAL: MW2 0x100bee88
// GLOBAL: MW2GBL 0x100b9060
// GLOBAL: MW2PREMERCS 0x100cc230
// GLOBAL: MW2MATROX 0x100c1c98
// GLOBAL: MW23DFX 0x1007d558
// GLOBAL: MW2ATI 0x10072558
// GLOBAL: MW2S3 0x1007dd10
// GLOBAL: MW2POWERVR 0x100705a0
static MechChar g_iniLine[0x85];

// Finds the section p_section in mw2.ini for GetIniValue. Returns 0, 0x36 when the file can't
// be opened or 0x3f when the section isn't there. A line starting with '[' ends the search.
// FUNCTION: MW2 0x1006c6c0
// FUNCTION: MW2GBL 0x1001d8c0
// FUNCTION: MW2PREMERCS 0x10072850
// FUNCTION: MW2MATROX 0x1000a170
// FUNCTION: MW23DFX 0x1003b370
// FUNCTION: MW2ATI 0x10039f30
// FUNCTION: MW2S3 0x1003b5b0
// FUNCTION: MW2POWERVR 0x10034d70
MechS32 FindIniSection(MechChar* p_section)
{
	FILE* file;
	MechChar* line;
	MechChar* end;
	MechChar buffer[0x85];

	g_iniSectionOffset = -1;
#ifdef MW2_INI_UPPER_NAME
	file = fopen("MW2.INI", "rt");
#else
	file = fopen("mw2.ini", "rt");
#endif
	if (!file) {
#ifdef MW2_INI_ERROR_CODES
		return 0x41;
#else
		return 0x36;
#endif
	}

	p_section = TrimWhitespace(p_section);
	for (;;) {
		if (!fgets(buffer, 0x85, file)) {
			fclose(file);
#ifdef MW2_INI_ERROR_CODES
			return 0x4a;
#else
			return 0x3f;
#endif
		}

		line = buffer + strspn(buffer, " \t");
#ifdef MW2_INI_SECTION_HEADERS
		if (*line != '[') {
			continue;
		}

		line++;
#else
		if (*line == '[') {
			break;
		}
#endif

		end = strchr(line, ']');
		if (!end) {
			continue;
		}

		*end = '\0';
		if (!_strcmpi(TrimWhitespace(line), p_section)) {
			break;
		}
	}

	g_iniSectionOffset = ftell(file);
	fclose(file);
	return 0;
}

// Returns the value of p_key in the section FindIniSection found, or an empty string. The
// value's last character (the newline) is cut off.
// FUNCTION: MW2 0x1006c817
// FUNCTION: MW2GBL 0x1001da17
// FUNCTION: MW2PREMERCS 0x100729ad
// FUNCTION: MW2MATROX 0x1000a2a0
// FUNCTION: MW23DFX 0x1003b450
// FUNCTION: MW2ATI 0x1003a010
// FUNCTION: MW2S3 0x1003b690
// FUNCTION: MW2POWERVR 0x10034e50
#ifdef MW2_INI_COMMENTS
MechChar* GetIniValue(MechChar* p_key, MechS32 p_raw)
#else
MechChar* GetIniValue(MechChar* p_key)
#endif
{
	FILE* file;
	MechChar* value;
	size_t length;
	MechChar* line;
#ifdef MW2_INI_COMMENTS
	size_t end;
#endif

#ifdef MW2_INI_UPPER_NAME
	if (g_iniSectionOffset == -1 || !(file = fopen("MW2.INI", "rt"))) {
#else
	if (g_iniSectionOffset == -1 || !(file = fopen("mw2.ini", "rt"))) {
#endif
		return "";
	}

	fseek(file, g_iniSectionOffset, SEEK_SET);
	p_key = TrimWhitespace(p_key);
	for (;;) {
		value = "";
		if (!fgets(g_iniLine, 0x85, file)) {
			break;
		}

		line = g_iniLine + strspn(g_iniLine, " \t");
		if (*line == '[') {
			break;
		}

		value = strchr(line, '=');
		if (!value) {
			continue;
		}

		*value = '\0';
		value++;
		if (!_strcmpi(TrimWhitespace(line), p_key)) {
			break;
		}
	}

	fclose(file);
	length = strlen(value);
	if (length > 0) {
		value[length - 1] = '\0';
	}

#ifdef MW2_INI_COMMENTS
	if (!p_raw) {
		end = strcspn(value, ";");
		value[end] = '\0';
		value = TrimWhitespace(value);
	}
#endif

	return value;
}

// Cuts the whitespace off both ends of p_string, in place.
// FUNCTION: MW2 0x1006c968
// FUNCTION: MW2GBL 0x1001db9a
// FUNCTION: MW2PREMERCS 0x10072b30
// FUNCTION: MW2MATROX 0x1000a3f1
// FUNCTION: MW23DFX 0x1003b540
// FUNCTION: MW2ATI 0x1003a100
// FUNCTION: MW2S3 0x1003b780
// FUNCTION: MW2POWERVR 0x10034f40
MechChar* TrimWhitespace(MechChar* p_string)
{
	MechS32 length;

	if (p_string) {
		while (isspace(*p_string)) {
			p_string++;
		}

		length = strlen(p_string);
		while (length-- > 0 && isspace(p_string[length])) {
		}

		p_string[length + 1] = '\0';
	}

	return p_string;
}
