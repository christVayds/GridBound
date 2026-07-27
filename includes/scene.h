#ifndef SCENE_H
#define SCENE_H

#include <stdint.h>

typedef enum{
  SCENE_MAINMENU,
  SCENE_GAMEPLAY,
  SCENE_GAMEOVER,
  SCENE_CREDITS,
  SCENE_VICTORY,
  SCENE_TILEEDITOR
} SceneType;

typedef struct{
  int32_t level;
} Scene;

#endif
