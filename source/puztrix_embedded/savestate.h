#ifndef SAVESTATE_H
#define SAVESTATE_H

#include <stdint.h>

//reads what was saved, or starts from the defaults when there is nothing to trust.
//The high scores are read straight into HighScores (commonvars.h)
void initSaveState(void);
//one setting switches the sound and the music together
void setSoundOnSaveState(uint8_t value);
uint8_t isSoundOnSaveState(void);
//writes the sound setting and the current HighScores
void writeSaveState(void);

#endif
