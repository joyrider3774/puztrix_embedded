#include <stdint.h>
#include <string.h>
#include <stddef.h>
#include "commonvars.h"
#include "savestate.h"

// ===========================================================================
// What the game saves, kept in the platform's save storage
//
// Everything is one record, stamped with a magic value and a version and ended
// by a CRC over the bytes before it. That is what tells a never written sector,
// an older layout or a half finished write apart from real data. Anything that
// does not check out is replaced by the defaults rather than trusted.
//
// The levels themselves are not saved: the game hands out a password for every
// room and the room selector takes it back, the way the Game Boy original did
// ===========================================================================

#define SAVE_MAGIC        0x5054  //"PT"
#define SAVE_VERSION      2
#define STORE_SAVE_ADDR   0

typedef struct SaveRecord SaveRecord;
struct SaveRecord
{
	uint16_t magic;
	uint8_t  version;
	uint8_t  soundOn;   //sound and music, one setting
	uint32_t scores[MaxHighScores];
	uint8_t  levels[MaxHighScores];
	uint16_t crc;       //covers every byte before it
};

//fixed sizes, the scores start right after the header. Whatever padding the compiler adds is
//zeroed before a save, so it is the same every time and the crc over it holds
static_assert(offsetof(SaveRecord, scores) == 4, "the scores have to start right after the header");

#define STORE_TOTAL (STORE_SAVE_ADDR + sizeof(SaveRecord))

//the record has to fit in what the platform stores
static_assert(STORE_TOTAL <= PLATFORM_STORAGE_SIZE, "the saved record does not fit in PLATFORM_STORAGE_SIZE");

static uint8_t soundOn;

//CRC16 CCITT, small and more than enough to spot a corrupted record
static uint16_t SaveCrc(const uint8_t* data, uint8_t len)
{
	uint16_t crc = 0xFFFF;
	while (len--)
	{
		crc ^= (uint16_t)(*data++) << 8;
		for (uint8_t bit = 0; bit < 8; bit++)
			crc = (crc & 0x8000) ? (uint16_t)((crc << 1) ^ 0x1021) : (uint16_t)(crc << 1);
	}
	return crc;
}

static void defaultSaveState(void)
{
	soundOn = 1;
	for (uint8_t i = 0; i < MaxHighScores; i++)
	{
		HighScores[i].Score = 0;
		HighScores[i].Level = 0;
	}
}

//true when the storage held a record we can trust, the values are only taken over then
static bool loadSaveState(void)
{
	SaveRecord rec;
	uint8_t* bytes = (uint8_t*)&rec;
	Platform_StorageRead(STORE_SAVE_ADDR, bytes, sizeof(SaveRecord));

	if ((rec.magic != SAVE_MAGIC) || (rec.version != SAVE_VERSION) ||
		(rec.crc != SaveCrc(bytes, offsetof(SaveRecord, crc))))
		return false;

	soundOn = rec.soundOn;
	for (uint8_t i = 0; i < MaxHighScores; i++)
	{
		HighScores[i].Score = rec.scores[i];
		HighScores[i].Level = rec.levels[i];
	}
	return true;
}

static void saveSaveState(void)
{
	SaveRecord rec;
	//padding (if any) has to be the same every time, it is part of the crc
	memset(&rec, 0, sizeof(rec));
	rec.magic = SAVE_MAGIC;
	rec.version = SAVE_VERSION;
	rec.soundOn = soundOn;
	for (uint8_t i = 0; i < MaxHighScores; i++)
	{
		rec.scores[i] = HighScores[i].Score;
		rec.levels[i] = HighScores[i].Level;
	}
	rec.crc = SaveCrc((const uint8_t*)&rec, offsetof(SaveRecord, crc));

	//saving an unchanged record costs no write at all
	Platform_StorageWrite(STORE_SAVE_ADDR, (const uint8_t*)&rec, sizeof(SaveRecord));
}

//puts anything out of range back to its default, true if something had to change
static bool validateSaveState(void)
{
	bool changed = false;

	if (soundOn > 1)
	{
		changed = true;
		soundOn = 1;
	}

	//a level that does not exist means the entry cannot be trusted, it is cleared
	for (uint8_t i = 0; i < MaxHighScores; i++)
	{
		if (HighScores[i].Level > MaxLevels)
		{
			changed = true;
			HighScores[i].Score = 0;
			HighScores[i].Level = 0;
		}
	}

	return changed;
}

void initSaveState(void)
{
	//never written, written by an older layout or damaged, start clean so the
	//next save has something valid to build on
	if (!loadSaveState())
	{
		defaultSaveState();
		saveSaveState();
	}
	else if (validateSaveState())
		saveSaveState();
}

void setSoundOnSaveState(uint8_t value)
{
	soundOn = value ? 1 : 0;
}

uint8_t isSoundOnSaveState(void)
{
	return soundOn;
}

void writeSaveState(void)
{
	saveSaveState();
}
