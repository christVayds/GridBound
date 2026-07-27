#ifndef GAME_H
#define GAME_H

#include <raylib.h>
#include <stdint.h>
#include "scene.h"

#define SCREENWIDTH 512
#define SCREENHEIGHT 512
#define MAXFPS 60
#define MAXFONTSIZE 160

#define MAPWIDTH 9
#define MAPHEIGHT 9
#define TILESIZE 16
#define TILESCALE 3
#define MAPCOUNT 10

#define MAXSCENE 3
#define MAXCOLLECTIONPARTICLES 128

// COLOR 
#define BGCOLOR (Color){59, 51, 86, 255}

typedef enum{
  TILE_FLOOR,
  TILE_WALL,
  TILE_TRAP,
  TILE_SUNFLOWER,
  TILE_KEY,
  TILE_TELEPORTA,
  TILE_TELEPORTB,
  TILE_PUSHBLOCK,
  TILE_DOOR,
  TILE_LOCKEDDOOR,
  TILE_STAR
} TileType;

typedef struct{
  TileType tileType;
  Rectangle textureRec;
  Vector2 position;
  bool state;
  Color color; // for debuggiing
  float reloadTime;

  union{
    float timer;
    Vector2 connectedTile;
    Vector2 direction;
  };
} Tile;

typedef enum{
  FACING_UP,
  FACING_DOWN,
  FACING_LEFT,
  FACING_RIGHT
} Facing;

typedef struct{
  Rectangle textureRec; 
  Vector2 position;
  Vector2 targetPosition;
  Vector2 grid;
  int32_t moveCount;
  bool isAlive;
  bool moving;
  int32_t speed;
  int32_t keyCount;
  int32_t stars;
} Player;

// A small, screen-space particle burst that can be used by any collectible.
typedef struct{
  bool active;
  Vector2 start;
  Vector2 burstOffset;
  Vector2 target;
  float age;
  float duration;
  float size;
  Color color;
} CollectionParticle;

typedef struct{
  CollectionParticle particles[MAXCOLLECTIONPARTICLES];
} CollectionParticleEffect;

typedef struct{
  SceneType sceneType;
  Scene scene[MAXSCENE];
  Player player;
  Tile tiles[MAPWIDTH*MAPHEIGHT];
  int32_t currentMap;
  CollectionParticleEffect collectionParticles;
  uint8_t tileEditorData[MAPWIDTH*MAPHEIGHT];
  int32_t tileEditorCursor;
  int32_t tileEditorMap;
  uint8_t tileEditorSelectedTile;

  //assets 
  Font font;
  Texture2D texture; 
} Game;

void InitGame(Game *game);
void UpdateGame(Game *game);
void GetInputGame(Game *game);
void DrawGame(Game *game);
void CloseGame(Game *game);

void InitMap(Game *game);
const uint8_t *GetTileEditorData(const Game *game);

// Starts a collectible-style burst which gathers at a UI or world-space target.
void EmitCollectionParticles(Game *game, Vector2 source, Vector2 target, Color color, int32_t count);

#endif
