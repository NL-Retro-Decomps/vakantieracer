// What the game and the menu tell the skelet2d library. Defined in gm_body.cpp; the names are ours.
#ifndef GM_BODY_H
#define GM_BODY_H

int GetResolution();                   // 0x00433d70
void skelet2d_set_sound(int sound);    // 0x00433f00
int GetSound();                        // 0x00433f40
int GetSoundBuffers();                 // 0x00433f90
void SetMusicVolumeSetting(int value); // 0x00433fa0
int GetMusicVolumeSetting();           // 0x00433fb0: the volume of the music
int GetSfxVolumeSetting();             // 0x00433fd0: the volume of the other sounds
int GetDebug();                        // 0x00434130
int GetRenderfocus();                  // 0x00434220: the screen that is drawn on

void LoadSkeletSettings(const char* section);
void LoadPalettes();                          // 0x00434710
void skelet2d_init(void* instance, int show); // 0x00434af0
void CloseSkelet();                           // 0x00434b60

#endif
