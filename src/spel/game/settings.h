// What the race was started with: game.ini, raser.ini. Defined in gm_ini.cpp; the names are ours,
// most after the key in the file.
#ifndef SETTINGS_H
#define SETTINGS_H

const int MAX_STAGES = 30;
const int MAX_MUSIC = 30;

// The members lie at odd addresses, so the record is packed.
#pragma pack(push, 1)
struct StageRecord
{
    int m_isCity; // 0 is a road from start to finish, 1 a circuit
    char m_mapName[14];
    char m_textures[4][14];
    char m_lowSky[14];
    char m_highSky[14];
    char m_name[30];
    char m_music;
    short m_ambientRed;
    short m_ambientGreen;
    short m_ambientBlue;
    int m_timer;
};
#pragma pack(pop)

extern int g_stageCount;                 // 0x0054b910
extern StageRecord g_stages[MAX_STAGES]; // 0x0054b914
extern int g_musicCount;                 // 0x0054c9d6
extern char g_musicNames[MAX_MUSIC][14]; // 0x0054c9da
extern int g_music;                      // 0x0054cb7e: the piece that is played
extern int g_resolution;                 // 0x0054cb82
extern int g_isPaletteMode;              // 0x0054cb86: 256 colors
extern int g_stage;                      // 0x0054cb8a
extern int g_isRunning; // 0x0054cb8e
extern int g_gameState;                  // 0x0054cb92
extern int g_background;                 // 0x0054cb96
extern int g_resizeTextures;             // 0x0054cb9a
extern int g_startChunk;                 // 0x0054cb9e
extern int g_visibleChunks;              // 0x0054cba2
extern int g_shadowType;              // 0x0054cba6, the object type of a shadow
extern int g_sound3d;                    // 0x0054cbaa
extern int g_fuelPrice;                  // 0x0054cbae
extern int g_isRaceRunning; // 0x0054cbb2
extern int g_textureCopy;                // 0x0054cbba
extern int g_collisionsOff;              // 0x0054cbbe
extern int g_isHighColor; // 0x0054cbc2
extern int g_difficulty;              // 0x0054cbc6, "difficulty" in game.ini
extern int g_pauseMode; // 0x0054cbca
extern int g_frame;                      // 0x0054cbce
extern int g_fog;                        // 0x0054cbd2
extern int g_waitForVerticalBlank;       // 0x0054cbd6
extern int g_direction;                  // 0x0054cbda: of the stage
extern int g_lapRecord;                  // 0x0054cbde
extern int g_raceRecord;                 // 0x0054cbe2
extern int g_lastLapTime;                // 0x0054cbe6
extern int g_lap;                        // 0x0054cbea: how many laps the player has driven
extern int g_lapCount;                   // 0x0054cbee
extern int g_textureFilter;              // 0x0054cbf2
extern int g_clouds;                     // 0x0054cbf6
extern int g_finishFlag;                 // 0x0054cbfa
extern int g_skidMarks;                  // 0x0054cbfe
extern int g_fadeSkidMarks;              // 0x0054cc02
extern int g_steeringModel;              // 0x0054cc06
extern int g_particles;                  // 0x0054cc0a
extern int g_rainParticles;              // 0x0054cc0e
extern int g_overlayDisabled;            // 0x0054cc12
extern int g_overlayDetail;              // 0x0054cc16
extern int g_sourceBlends;               // 0x0054cc1a: the capabilities of the video card
extern int g_destinationBlends;          // 0x0054cc1e
extern int g_objectLights;               // 0x0054cc22
extern int g_aiModel;                    // 0x0054cc26
extern int g_trafficAiModel;             // 0x0054cc2a
extern int g_gamma;                      // 0x0054cc2e
extern int g_alphaBlending;              // 0x0054cc32
extern int g_difficultyModifier;         // 0x0054cc36: "dif_mod" in game.ini
extern int g_demo;                       // 0x0054cc3a
extern int g_tweakMode;                  // 0x0054cc3e
extern int g_isBritish;                  // 0x0054cc42: the cars keep left
extern int g_league;                     // 0x0054cc46: 0 to 2
extern int g_hasPolice;                  // 0x0054cc4a
extern int g_hasTraffic;                 // 0x0054cc4e
extern int g_hasOpponents;               // 0x0054cc52
extern int g_hasCheckpoints;             // 0x0054cc56
extern int g_isInvulnerable;             // 0x0054cc5a
extern int g_radar;                      // 0x0054cc5e
extern float g_fieldOfView; // 0x0054cc62
extern int g_checkpointSpeed;            // 0x004feee4
extern int g_isRaceStopped;              // 0x0054cbb6

#endif
