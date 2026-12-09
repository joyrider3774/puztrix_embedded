#ifndef SOUND_H
#define SOUND_H

#include <stdint.h>

#define musWinner 1
#define musLoser 2
#define musErase 3

#define SFX_SUSTAIN 100

void playMenuSound(void);
void playMenuSelectSound(void);
void playErrorSound(void);
void playWinSound(void);
void playScoreSound(void);
void playEraseSound(void);
void playNoMovesSound(void);
void playSoundDirectionMove(void);
void playGameOverSound(void);
void playMenuBackSound(void);

void initSound();
void SelectMusic(uint8_t musicFile, uint8_t loop);
void initMusic();
void setMusicOn(uint8_t value);
void setSoundOn(uint8_t value);
void musicTimer();
void processSound();
uint8_t isMusicOn();
uint8_t isSoundOn();

#endif