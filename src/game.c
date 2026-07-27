#include "game.h"

#include <stdio.h>
#include <math.h>

static void DrawMap(Tile *tiles, Game *game);
static void StartTransition(SceneType scene, bool rMap, Vector2 center, Vector2 targetCenter);
static float GetMaxTransitionRadius(Vector2 center);
static void UpdateTiles(Game *game);
static bool CheckCollision(Rectangle rec1, Rectangle rec2);
static void UpdateCollectionParticles(Game *game);
static void DrawCollectionParticles(const Game *game);
static void DrawTextWave(Font font, const char *text, Vector2 position, float fontSize, float spacing, Color color, float time, float amplitude, float frequency, float speed);
static void InitTileEditor(Game *game);
static void LoadTileEditorMap(Game *game);
static void PrintTileEditorData(const Game *game);
static Rectangle GetTileTextureRec(uint8_t tileData);

static Vector2 prevGrid;
static int32_t moveCount;

// transition
static bool transition = false;
static float transitionRadius = 0;
static float transitionMaxRadius = 0;
static SceneType targetScene = SCENE_MAINMENU;
static int32_t transitionDir = 0;
static int32_t transitionSpeed = 380;
static bool resetMap = false;
static Vector2 transitionCenter = {0, 0};
static Vector2 transitionTargetCenter = {0, 0};

#define SOUNDCOUNT 3
#define MUSICCOUNT 4
static Sound sfxs[SOUNDCOUNT];
static Music musics[MUSICCOUNT];
static Music *currentMusic;

// player is pushed
static bool pushed = false;
static Vector2 pushDirection = {0, 0};
static Vector2 buttonSize = {192+32, 64};
static Color btnColor = {0, 153, 219, 255};
static Color btnColor2 = {0, 153, 219, 255};
static uint32_t particleRandomState = 0xC0FFEEu;

/*

{
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
  0,0,0,0,0,0,0,0,0,
}

*/

static uint8_t mapData[MAPCOUNT][MAPWIDTH*MAPHEIGHT] = { 
  {
    0,16,0,0,2,0,0,0,0,
    0,0,0,0,2,0,17,0,0,
    0,15,17,0,2,0,0,17,0,
    0,15,9,0,2,0,12,14,0,
    0,17,4,0,2,0,0,0,0,
    0,0,15,0,2,0,16,0,0,
    0,0,0,0,2,0,0,16,0,
    17,15,0,0,2,0,16,0,0,
    0,0,0,0,2,0,0,0,0
  },
  { // 2 
    0,0,0,0,0,0,15,16,15,
    15,15,15,16,17,0,0,0,0,
    0,0,15,15,15,0,15,16,0,
    0,9,0,16,16,0,15,0,0,
    0,10,0,0,0,0,0,1,14,
    0,0,0,2,2,2,12,1,2,
    0,16,17,17,0,0,0,1,0,
    0,16,16,17,0,0,0,1,0,
    0,0,0,0,16,16,16,1,0
  },
  { // 3 
    0,0,1,1,1,17,3,0,17,
    15,17,17,17,1,17,0,17,16,
    15,0,0,17,1,0,16,17,0,
    15,15,9,0,1,17,0,17,0,
    5,0,0,0,1,0,0,6,0,
    17,16,16,17,1,16,0,0,0,
    17,16,16,17,1,0,0,3,0,
    0,15,12,8,2,0,16,4,17,
    0,0,15,17,2,0,17,16,16
  },
  { // 4 
    1,1,1,1,1,1,1,1,1,
    14,15,0,2,16,1,15,16,1,
    1,10,0,0,0,1,12,17,1,
    1,15,17,0,17,1,17,2,1,
    1,17,17,3,17,1,15,2,1,
    1,16,17,2,16,1,16,3,1,
    1,17,17,2,17,1,2,17,1,
    0,17,15,2,0,0,16,15,1,
    9,15,8,1,1,1,1,1,1
  },
  { // 5
    4,16,17,1,17,16,0,1,0,
    3,1,17,1,9,17,17,1,0,
    0,1,0,1,0,16,17,1,16,
    17,17,17,0,17,0,16,1,17,
    1,1,1,1,1,0,0,1,17,
    17,17,17,17,16,0,3,1,17,
    1,1,17,1,1,0,1,1,17,
    0,16,16,16,17,17,0,1,6,
    5,1,14,0,17,16,11,1,12
  },
  { // 6
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    1,1,1,1,1,1,1,1,1,
    0,0,2,0,2,0,2,0,1,
    9,0,2,0,2,0,2,0,12,
    0,0,2,0,2,0,2,0,1,
    1,1,1,1,1,1,1,1,1,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0
  },
  { // 7
    0,0,0,0,0,0,0,0,9,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    0,14,13,3,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0,
    0,0,0,0,0,0,0,0,0
  }, 
  { // 8 
    2,2,2,2,1,1,1,1,1,
    17,17,0,6,2,0,0,12,1,
    16,3,1,1,1,16,0,0,1,
    16,17,1,9,1,17,16,16,1,
    17,16,1,16,1,16,17,17,1,
    17,4,1,16,1,16,17,16,1,
    17,0,0,5,2,2,2,8,1,
    16,16,16,17,0,16,16,14,1,
    17,16,17,17,1,1,1,1,1
  },
  { // 9
    1,17,0,16,15,11,16,7,15,
    1,15,0,17,16,11,15,15,0,
    1,5,0,15,16,11,0,14,15,
    0,0,0,0,16,1,6,16,15,
    15,10,0,16,15,1,16,16,15,
    16,2,0,16,17,1,16,3,15,
    17,2,0,16,15,1,15,2,16,
    16,2,17,0,16,1,15,2,16,
    8,2,17,17,9,1,13,1,4
  }, 
  { // 10
    1,10,16,16,17,17,16,3,1,
    1,16,1,1,1,1,1,0,16,
    14,17,1,1,3,2,1,1,17,
    1,16,1,1,1,2,1,2,16,
    1,16,1,4,17,2,1,2,14,
    1,17,2,3,1,2,1,2,1,
    1,17,1,16,1,2,2,2,1,
    1,9,1,17,1,8,1,1,1,
    1,1,10,2,2,2,2,13,1
  }
};

void InitGame(Game *game){
  moveCount = 10;
  pushed = false;
  pushDirection = (Vector2){0, 0};
  game->collectionParticles = (CollectionParticleEffect){0};
  game->sceneType = SCENE_MAINMENU;
  game->player = (Player){
    .textureRec={0,16,TILESIZE,TILESIZE},
    .position={0, 0},
    .targetPosition={0,0},
    .grid={0,0},
    .moving=false,
    .moveCount=moveCount+5,
    .speed=320,
    .isAlive=true,
    .keyCount=0,
    .stars=0
  };
  game->currentMap = 0;

  prevGrid = (Vector2){game->player.grid.x, game->player.grid.y};

  // initialize resources 
  game->font = LoadFontEx("resources/fonts/Pixellari.ttf", MAXFONTSIZE, NULL, 0);
  game->texture = LoadTexture("resources/textures/gridBound.png");
  
  // load sfx 
  sfxs[0] = LoadSound("resources/audio/player_move1.wav");
  sfxs[1] = LoadSound("resources/audio/object_move3.wav");
  sfxs[2] = LoadSound("resources/audio/object_move1.wav");

  //load musics 
  musics[0] = LoadMusicStream("resources/audio/gameloop.ogg");
  musics[1] = LoadMusicStream("resources/audio/Main.ogg");
  musics[2] = LoadMusicStream("resources/audio/finish.ogg");
  musics[3] = LoadMusicStream("resources/audio/gameover.ogg");
  currentMusic = &musics[1];
  PlayMusicStream(*currentMusic);

  // set texture filters
  SetTextureFilter(game->font.texture, TEXTURE_FILTER_POINT);
  SetTextureFilter(game->texture, TEXTURE_FILTER_POINT);
}

void CloseGame(Game *game){
  UnloadFont(game->font);
  UnloadTexture(game->texture);

  for(int32_t i=0;i<SOUNDCOUNT;i++)
    UnloadSound(sfxs[i]);

  for(int32_t i=0;i<MUSICCOUNT;i++)
    UnloadMusicStream(musics[i]);
}

void UpdateGame(Game *game){
  UpdateCollectionParticles(game);

  // update transition 
  if(transition){
    if(transitionDir == 0){
      transitionDir = 1;
    }

    transitionRadius += (transitionSpeed * GetFrameTime()) * transitionDir;

    if(transitionDir == 1 && transitionRadius >= transitionMaxRadius){
      transitionRadius = transitionMaxRadius;
      transitionDir = -1;
      game->sceneType = targetScene;

      if(resetMap){
        InitMap(game);
        resetMap = false;
      }

      transitionCenter = transitionTargetCenter;
      if(transitionCenter.x == 0 && transitionCenter.y == 0){
        transitionCenter = (Vector2){game->player.position.x + (TILESIZE*TILESCALE)/2.0f, game->player.position.y + (TILESIZE*TILESCALE)/2.0f};
      }
      transitionMaxRadius = GetMaxTransitionRadius(transitionCenter);
    }

    if(transitionDir == -1 && transitionRadius <= 0){
      transitionRadius = 0;
      transitionDir = 0;
      transition = false;
    }
  }

  switch(game->sceneType){
    default:
      break;
    case SCENE_GAMEPLAY:
      UpdateTiles(game); 
      
      // check if moveCount is equal or less than 0
      if(game->player.moveCount <= 0 || !game->player.isAlive){ 
        StartTransition(SCENE_GAMEPLAY, true, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}); 
        game->player.moveCount = moveCount;
        game->player.isAlive = true;
      }
      currentMusic = &musics[0];
      break;
    case SCENE_MAINMENU:
      currentMusic = &musics[1];
      break;
    case SCENE_GAMEOVER:
      break;
    case SCENE_VICTORY:
      break;
    case SCENE_TILEEDITOR:
      currentMusic = &musics[1];
      break;
  }

  UpdateMusicStream(*currentMusic);
}

void GetInputGame(Game *game){
  Player *player = &game->player;
  switch(game->sceneType){
    default:
      break;
    case SCENE_GAMEPLAY:{
      // Forced pushblock movement owns the player until it reaches a wall.
      if(!player->moving && !pushed){
        // prevent from moving if player is not alive
        if(!player->isAlive || transition) return;

        int32_t dx = 0, dy = 0;
        if(IsKeyPressed(KEY_RIGHT) || IsKeyPressed(KEY_D)){ 
          dx = 1;
          player->textureRec.x = 32;
          PlaySound(sfxs[0]);
        } else if(IsKeyPressed(KEY_LEFT) || IsKeyPressed(KEY_A)){
          dx = -1;
          player->textureRec.x = 48;
          PlaySound(sfxs[0]);
        } else if(IsKeyPressed(KEY_UP) || IsKeyPressed(KEY_W)){
          dy = -1;
          player->textureRec.x = 16;
          PlaySound(sfxs[0]);
        } else if(IsKeyPressed(KEY_DOWN) || IsKeyPressed(KEY_S)){
          dy = 1;
          player->textureRec.x = 0;
          PlaySound(sfxs[0]);
        }


        // if player moves
        if(dx != 0 || dy != 0){
          prevGrid.x = player->grid.x;
          prevGrid.y = player->grid.y;
          player->grid.x += dx;
          player->grid.y += dy;
          player->targetPosition.x = player->grid.x*(TILESIZE*TILESCALE);
          player->targetPosition.y = player->grid.y*(TILESIZE*TILESCALE);
          player->moving = true;
          player->moveCount--;
        }
      } else {
        // if the player is moving
        float step = player->speed*GetFrameTime();
        Vector2 position = player->position;
        if(position.x != player->targetPosition.x){
          position.x += (player->targetPosition.x - position.x > 0) ? step : -step;
          
          // snap when close enough 
          if(fabsf(position.x - player->targetPosition.x) < step) position.x = player->targetPosition.x;
        }
        
        if(position.y != player->targetPosition.y){
          position.y += (player->targetPosition.y - position.y > 0) ? step : -step;
          
          // snap when close enough
          if(fabsf(position.y - player->targetPosition.y) < step) position.y = player->targetPosition.y;
        }

        // snap the position
        if(position.x == player->targetPosition.x && position.y == player->targetPosition.y){
          if(pushed){
            // Keep moving in the pushblock's direction.  Collision with a wall
            // below restores this saved grid position and releases the player.
            prevGrid = player->grid;
            player->grid.x += pushDirection.x;
            player->grid.y += pushDirection.y;
            player->targetPosition.x = player->grid.x*(TILESIZE*TILESCALE);
            player->targetPosition.y = player->grid.y*(TILESIZE*TILESCALE);
          } else {
            player->moving = false;
          }
        }

        // check bound / prevent player from moving less than zero 
        if(position.x < 0 || position.y < 0 || position.x > (TILESIZE*8)*TILESCALE || position.y > (TILESIZE*8)*TILESCALE) {
          position.x = player->position.x;
          position.y = player->position.y;
          player->targetPosition = position;
          player->grid = prevGrid;
          player->moving = false;
          player->moveCount++;
        }
       
        // check collision
        for(int32_t y=0;y<MAPHEIGHT;y++){
          for(int32_t x=0;x<MAPWIDTH;x++){
            int32_t i = y * MAPWIDTH + x;

            Tile *tile = &game->tiles[i];
            bool collide = CheckCollision(
              (Rectangle){position.x, position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE}, 
              (Rectangle){tile->position.x, tile->position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE}
            );

            // for wallCollision
            bool wallCollide = CheckCollisionRecs(
              (Rectangle){position.x, position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE}, 
              (Rectangle){tile->position.x, tile->position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE}
            );

            if(wallCollide && tile->tileType == TILE_WALL){
              // reset position
              position.x = player->position.x;
              position.y = player->position.y;
              player->targetPosition = position;
              player->grid = prevGrid;
              player->moving = false;
              pushed = false;
              pushDirection = (Vector2){0, 0};
            }

            if(collide && tile->tileType){ 
              switch(tile->tileType){
                // collide to a wall 
                /*case TILE_WALL:
                  // reset position
                  position.x = player->position.x;
                  position.y = player->position.y;
                  player->targetPosition = position;
                  player->grid = prevGrid;
                  player->moving = false;
                  pushed = false;
                  pushDirection = (Vector2){0, 0};
                  break;*/
                case TILE_TRAP:
                  if(tile->state)
                    player->isAlive = false;
                  break;
                case TILE_SUNFLOWER:
                  if(!player->moving && tile->state){
                    player->moveCount = moveCount;
                    tile->state = false;
                    EmitCollectionParticles(
                      game,
                      (Vector2){tile->position.x + (TILESIZE * TILESCALE) / 2.0f,
                                tile->position.y + (TILESIZE * TILESCALE) / 2.0f},
                      (Vector2){(SCREENWIDTH-76)+32, 16+32},
                      YELLOW,
                      128
                    );
                    //tile->tileType = TILE_FLOOR;
                    tile->textureRec = (Rectangle){112, 16, TILESIZE, TILESIZE};
                  }
                  break;
                case TILE_KEY:
                  if(tile->state){ // check if key is not yet taken
                    player->keyCount++;
                    tile->tileType = TILE_FLOOR;
                    tile->textureRec.x = 0;
                    tile->textureRec.y = 0;

                    EmitCollectionParticles(
                      game,
                      (Vector2){tile->position.x + (TILESIZE * TILESCALE) / 2.0f,
                                tile->position.y + (TILESIZE * TILESCALE) / 2.0f},
                      (Vector2){(SCREENWIDTH-44)+16, 128+16},
                      YELLOW,
                      128
                    );
                  }
                  break;
                case TILE_TELEPORTA: {
                  position.x = tile->connectedTile.x;
                  position.y = tile->connectedTile.y;
                  player->targetPosition = position;
                  player->grid.x = (int32_t)(tile->connectedTile.x / (TILESIZE*TILESCALE));
                  player->grid.y = (int32_t)(tile->connectedTile.y / (TILESIZE*TILESCALE));
                  prevGrid = player->grid;
                  player->moving = false;
                  break;
                }
                case TILE_PUSHBLOCK:
                  if(pushed || (tile->reloadTime > 0)) continue;
                  pushed = true;
                  pushDirection = tile->direction;
                  tile->reloadTime = 1.0f;
                  tile->textureRec.x += 32;
                  // The push starts from the pushblock tile, so a wall on the
                  // first forced step sends the player back to that tile.
                  prevGrid = player->grid;
                  player->grid.x += tile->direction.x;
                  player->grid.y += tile->direction.y;
                  player->targetPosition.x = player->grid.x*(TILESIZE*TILESCALE);
                  player->targetPosition.y = player->grid.y*(TILESIZE*TILESCALE);
                  PlaySound(sfxs[1]);
                  break;
                case TILE_DOOR: {
                  if(transition) return;
                  Vector2 doorCenter = (Vector2){tile->position.x + (TILESIZE*TILESCALE)/2.0f, tile->position.y + (TILESIZE*TILESCALE)/2.0f};
                  game->currentMap++;
                  if(game->currentMap >= MAPCOUNT){
                    game->currentMap = 0;
                    StartTransition(SCENE_VICTORY, false, doorCenter, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
                    currentMusic = &musics[2];
                    PlayMusicStream(*currentMusic);
                  } else {
                    printf("current map %d\n", game->currentMap);
                    StartTransition(SCENE_GAMEPLAY, true, doorCenter, (Vector2){0, 0});
                    PlaySound(sfxs[0]);
                  }
                } break;
                case TILE_LOCKEDDOOR: {
                  if(transition) return;
                  if(player->keyCount <= 0) return;
                  player->keyCount--;
                  Vector2 doorCenter = (Vector2){tile->position.x + (TILESIZE*TILESCALE)/2.0f, tile->position.y + (TILESIZE*TILESCALE)/2.0f};
                  game->currentMap++;
                  if(game->currentMap >= MAPCOUNT){
                    game->currentMap = 0;
                    StartTransition(SCENE_VICTORY, false, doorCenter, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
                    currentMusic = &musics[2];
                    PlayMusicStream(*currentMusic);
                  } else {
                    printf("current map %d\n", game->currentMap);
                    StartTransition(SCENE_GAMEPLAY, true, doorCenter, (Vector2){0, 0});
                    PlaySound(sfxs[0]);
                  }
                } break;
                case TILE_STAR:
                  if(tile->state && !player->moving){
                    tile->state = false;
                    player->stars++;
                    player->moveCount += 5;
                    tile->tileType = TILE_FLOOR;
                    tile->textureRec.x = 0;
                    tile->textureRec.y = 0;
                  }
                  break;
                default:
                  break;
              }
            }
          }
        }

        // update position 
        player->position = position;
      }
      break;
    }
    case SCENE_MAINMENU:
      if(transition) return;
      if(IsKeyPressed(KEY_L)){
        InitTileEditor(game);
        game->sceneType = SCENE_TILEEDITOR;
        PlaySound(sfxs[0]);
        break;
      }
      if(IsKeyPressed(KEY_ENTER)){
        StartTransition(SCENE_GAMEPLAY, true, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
        PlaySound(sfxs[0]);
        currentMusic = &musics[0];
        PlayMusicStream(*currentMusic);
      }

      btnColor = (Color){0, 153, 219, 255};
      btnColor2 = (Color){0, 153, 219, 255};
      if(CheckCollisionPointRec(GetMousePosition(), (Rectangle){32, 240, buttonSize.x, buttonSize.y})){ 
        btnColor = (Color){192, 203, 220, 255};
      }
      else if(CheckCollisionPointRec(GetMousePosition(), (Rectangle){32, 320, buttonSize.x, buttonSize.y})){
        btnColor2 = (Color){192, 203, 220, 255};
      }
      if(IsMouseButtonPressed(0)){
        if(CheckCollisionPointRec(GetMousePosition(), (Rectangle){32, 240, buttonSize.x, buttonSize.y})){
          StartTransition(SCENE_GAMEPLAY, true, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
          currentMusic = &musics[0];
          PlayMusicStream(*currentMusic);
        }
        else if(CheckCollisionPointRec(GetMousePosition(), (Rectangle){32, 320, buttonSize.x, buttonSize.y})){
          StartTransition(SCENE_CREDITS, false, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
          currentMusic = &musics[1];
          PlayMusicStream(*currentMusic);
        }
        PlaySound(sfxs[0]);
      }
      break;
    case SCENE_TILEEDITOR:
      if(IsKeyPressed(KEY_ESCAPE)){
        game->sceneType = SCENE_MAINMENU;
        break;
      }
      if(IsKeyPressed(KEY_ENTER)){
        PrintTileEditorData(game);
        game->sceneType = SCENE_MAINMENU;
        PlaySound(sfxs[0]);
        break;
      }
      if(IsKeyPressed(KEY_TAB)){
        game->tileEditorMap = (game->tileEditorMap + 1) % MAPCOUNT;
        LoadTileEditorMap(game);
        break;
      }
      if(IsKeyPressed(KEY_LEFT) && game->tileEditorCursor % MAPWIDTH > 0)
        game->tileEditorCursor--;
      if(IsKeyPressed(KEY_RIGHT) && game->tileEditorCursor % MAPWIDTH < MAPWIDTH - 1)
        game->tileEditorCursor++;
      if(IsKeyPressed(KEY_UP) && game->tileEditorCursor >= MAPWIDTH)
        game->tileEditorCursor -= MAPWIDTH;
      if(IsKeyPressed(KEY_DOWN) && game->tileEditorCursor < MAPWIDTH * (MAPHEIGHT - 1))
        game->tileEditorCursor += MAPWIDTH;
      if(IsKeyPressed(KEY_Q))
        game->tileEditorSelectedTile = (game->tileEditorSelectedTile + 17) % 18;
      if(IsKeyPressed(KEY_E))
        game->tileEditorSelectedTile = (game->tileEditorSelectedTile + 1) % 18;
      if(IsKeyPressed(KEY_SPACE))
        game->tileEditorData[game->tileEditorCursor] = game->tileEditorSelectedTile;
      break;
    case SCENE_GAMEOVER:
      if(transition) return;

      if(IsKeyPressed(KEY_ENTER)){
        StartTransition(SCENE_GAMEPLAY, true, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
        PlaySound(sfxs[0]);
      }
      break;
    case SCENE_CREDITS:
      if(IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)){
        StartTransition(SCENE_MAINMENU, false, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
        PlaySound(sfxs[0]);
        currentMusic = &musics[1];
        PlayMusicStream(*currentMusic);
      }
      break;
    case SCENE_VICTORY:
      if(IsKeyPressed(KEY_SPACE) || IsKeyPressed(KEY_ENTER)){
        StartTransition(SCENE_MAINMENU, false, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f}, (Vector2){SCREENWIDTH/2.0f, SCREENHEIGHT/2.0f});
        PlaySound(sfxs[0]);
        currentMusic = &musics[1];
        PlayMusicStream(*currentMusic);
      }
      break;
  }
}

void DrawGame(Game *game){
  switch(game->sceneType){
    default:
      break;
    case SCENE_GAMEPLAY:
      // draw the map
      DrawMap(game->tiles, game);
      DrawRectangleLines(0, 0, (TILESIZE*9)*TILESCALE, (TILESIZE*9)*TILESCALE, WHITE);

      // draw the player 
      //DrawRectangle(game->player.position.x, game->player.position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE, WHITE);
      DrawTexturePro(
        game->texture, 
        game->player.textureRec, 
        (Rectangle){game->player.position.x, game->player.position.y, game->player.textureRec.width*TILESCALE, game->player.textureRec.height*TILESCALE}, 
        (Vector2){0, 0}, 
        0.0f, 
        WHITE
      );

      // UI
      // draw the remaining movecount of the player 
      char moveCountToText[32];
      sprintf(moveCountToText, "%02d", game->player.moveCount);
      DrawTextEx(game->font, moveCountToText, (Vector2){SCREENWIDTH-76, 16}, 64, 2, WHITE);
      
      sprintf(moveCountToText, "%02d", game->player.keyCount);
      DrawTexturePro(
        game->texture,
        (Rectangle){48,48, TILESIZE, TILESIZE},
        (Rectangle){SCREENWIDTH-84, 112, TILESIZE*TILESCALE, TILESIZE*TILESCALE},
        (Vector2){0, 0},
        0.0f,
        WHITE
      );
      DrawTextEx(game->font, moveCountToText, (Vector2){SCREENWIDTH-44, 128}, 32, 2, WHITE);

      DrawCollectionParticles(game);
      break;
    case SCENE_MAINMENU:
      //DrawTextEx(game->font, "GridBound", (Vector2){128, 96}, 64, 2, WHITE);
      DrawTexturePro(
        game->texture, 
        (Rectangle){32, 96, 64, 32}, 
        (Rectangle){64, 48, 64*6, 32*6}, 
        (Vector2){0, 0}, 
        0.0f, 
        WHITE
      );

      //DrawRectangle(32, 240, buttonSize.x, buttonSize.y, WHITE);
      //DrawRectangle(32, 320, buttonSize.x, buttonSize.y, WHITE);

      DrawTextEx(game->font, "Play", (Vector2){32, 240}, 64, 2, btnColor);
      DrawTextEx(game->font, "Credits", (Vector2){32, 320}, 64, 2, btnColor2);
      //DrawTextEx(game->font, "Press L for tile editor", (Vector2){32, 416}, 24, 2, WHITE);
      break;
    case SCENE_GAMEOVER:
      break;
    case SCENE_CREDITS:
      DrawTextEx(game->font, "GridBound", (Vector2){96, 96}, 64, 2, WHITE);
      DrawTextEx(game->font, "Yanji Games - Programmer", (Vector2){32, 176}, 32, 2, WHITE);
      DrawTextEx(game->font, "Sol Roach - Music", (Vector2){66, 208}, 32, 2, WHITE);
      DrawTextEx(game->font, "frankuwil - Pixel Art", (Vector2){74, 240}, 32, 2, WHITE);
      DrawTextEx(game->font, "Jake - SFX", (Vector2){153, 272}, 32, 2, WHITE);
      DrawTextEx(game->font, "Press SPACE to exit", (Vector2){32, SCREENHEIGHT-32}, 32, 2, WHITE);
      break;
    case SCENE_VICTORY: {
      // Draw VICTORY title
      Vector2 victoryTextSize = MeasureTextEx(game->font, "VICTORY", 64, 2);
      DrawTextEx(game->font, "VICTORY", (Vector2){(SCREENWIDTH - victoryTextSize.x)/2.0f, 64}, 64, 2, WHITE);
      
      // Draw star icon and count
      DrawTexturePro(
        game->texture, 
        (Rectangle){64, 16, TILESIZE, TILESIZE},
        (Rectangle){(SCREENWIDTH - TILESIZE*TILESCALE - 80)/2.0f, 180, TILESIZE*TILESCALE, TILESIZE*TILESCALE},
        (Vector2){0, 0},
        0.0f,
        WHITE
      );
      
      char starCountText[32];
      sprintf(starCountText, "%02d", game->player.stars);
      DrawTextEx(game->font, starCountText, (Vector2){(SCREENWIDTH - TILESIZE*TILESCALE - 80)/2.0f + TILESIZE*TILESCALE + 16, 188}, 48, 2, WHITE);
      
      // Draw Press SPACE text
      Vector2 pressSpaceSize = MeasureTextEx(game->font, "Press SPACE to continue", 32, 2);
      DrawTextEx(game->font, "Press ENTER to continue", (Vector2){(SCREENWIDTH - pressSpaceSize.x)/2.0f, SCREENHEIGHT - 80}, 32, 2, WHITE);
      break;
    }
    case SCENE_TILEEDITOR: {
      const int32_t editorTileSize = 40;
      const Vector2 editorOrigin = {76, 62};
      char selectedText[64];
      char mapText[32];
 
      DrawRectangle(434, 8, 52, 52, (Color){24, 20, 37, 255});
      DrawTexturePro(game->texture, GetTileTextureRec(game->tileEditorSelectedTile),
                     (Rectangle){436, 10, 48, 48}, (Vector2){0, 0}, 0.0f, WHITE);
      DrawRectangleLinesEx((Rectangle){434, 8, 52, 52}, 2.0f, YELLOW);
      for(int32_t y = 0; y < MAPHEIGHT; y++){
        for(int32_t x = 0; x < MAPWIDTH; x++){
          int32_t index = y * MAPWIDTH + x;
          Vector2 position = {editorOrigin.x + x * editorTileSize, editorOrigin.y + y * editorTileSize};
          DrawTexturePro(game->texture, GetTileTextureRec(game->tileEditorData[index]),
                         (Rectangle){position.x, position.y, editorTileSize, editorTileSize},
                         (Vector2){0, 0}, 0.0f, WHITE);
          DrawRectangleLinesEx((Rectangle){position.x, position.y, editorTileSize, editorTileSize},
                               index == game->tileEditorCursor ? 3.0f : 1.0f,
                               index == game->tileEditorCursor ? YELLOW : DARKGRAY);
        }
      }

      sprintf(mapText, "TILE EDITOR  MAP %d", game->tileEditorMap + 1);
      DrawTextEx(game->font, mapText, (Vector2){106, 16}, 32, 2, WHITE);

      sprintf(selectedText, "Tile: %02d  Q/E choose  SPACE place", game->tileEditorSelectedTile);
      DrawTextEx(game->font, selectedText, (Vector2){46, 432}, 24, 2, WHITE);
      DrawTextEx(game->font, "TAB map  ENTER output  ESC back", (Vector2){28, 468}, 24, 2, WHITE);
      break;
    }
  }
  // transition 
  if(transition){
    DrawCircleV(transitionCenter, transitionRadius, (Color){24, 20, 37, 255});
  }
}

const uint8_t *GetTileEditorData(const Game *game){
  return game->tileEditorData;
}

static void InitTileEditor(Game *game){
  game->tileEditorMap = game->currentMap;
  LoadTileEditorMap(game);
}

static void LoadTileEditorMap(Game *game){
  for(int32_t i = 0; i < MAPWIDTH * MAPHEIGHT; i++)
    game->tileEditorData[i] = mapData[game->tileEditorMap][i];
  game->tileEditorCursor = 0;
  game->tileEditorSelectedTile = game->tileEditorData[0];
}

static void PrintTileEditorData(const Game *game){
  printf("Tile editor output (1D array):\n{");
  for(int32_t i = 0; i < MAPWIDTH * MAPHEIGHT; i++){
    if(i % MAPWIDTH == 0) printf("\n  ");
    printf("%u%s", game->tileEditorData[i], i == MAPWIDTH * MAPHEIGHT - 1 ? "" : ",");
  }
  printf("\n}\n");
}

static Rectangle GetTileTextureRec(uint8_t tileData){
  switch(tileData){
    case 1: return (Rectangle){80, 32, TILESIZE, TILESIZE};
    case 2: return (Rectangle){96, 0, TILESIZE, TILESIZE};
    case 3: return (Rectangle){96, 16, TILESIZE, TILESIZE};
    case 4: return (Rectangle){48, 48, TILESIZE, TILESIZE};
    case 5: return (Rectangle){0, 96, TILESIZE, TILESIZE};
    case 6: return (Rectangle){16, 96, TILESIZE, TILESIZE};
    case 7: return (Rectangle){0, 80, TILESIZE, TILESIZE};
    case 8: return (Rectangle){16, 80, TILESIZE, TILESIZE};
    case 9: return (Rectangle){0, 16, TILESIZE, TILESIZE};
    case 10: return (Rectangle){0, 64, TILESIZE, TILESIZE};
    case 11: return (Rectangle){16, 64, TILESIZE, TILESIZE};
    case 12:
    case 13: return (Rectangle){32, 48, TILESIZE, TILESIZE};
    case 14: return (Rectangle){64, 16, TILESIZE, TILESIZE};
    case 15: return (Rectangle){16, 0, TILESIZE, TILESIZE};
    case 16: return (Rectangle){32, 0, TILESIZE, TILESIZE};
    case 17: return (Rectangle){48, 0, TILESIZE, TILESIZE};
    default: return (Rectangle){0, 0, TILESIZE, TILESIZE};
  }
}

void InitMap(Game *game){
  Tile *tileptr = NULL;
  Vector2 *positionptr = NULL;

  pushed = false;
  pushDirection = (Vector2){0, 0};
  
  for(int32_t y=0;y<MAPHEIGHT;y++){
    for(int32_t x=0;x<MAPWIDTH;x++){
      Tile tile = {0};
      tile.position.x = (TILESIZE*TILESCALE)*x;
      tile.position.y = (TILESIZE*TILESCALE)*y;
      tile.state = false;
      tile.color = GRAY;
      tile.textureRec = (Rectangle){0, 0, TILESIZE, TILESIZE};
      tile.reloadTime = 0.0f;

      int32_t i = y * MAPWIDTH + x;
      switch(mapData[game->currentMap][i]){
        case 0: // floor 
          tile.tileType = TILE_FLOOR;
          break;
        case 1: // wall 
          tile.tileType = TILE_WALL;
          tile.textureRec = (Rectangle){80, 32, TILESIZE, TILESIZE};
          break;
        case 2: // trap / spike 
          tile.tileType = TILE_TRAP;
          tile.state = true;
          tile.color = RED;
          tile.timer = 0;
          tile.textureRec = (Rectangle){96, 0, TILESIZE, TILESIZE};
          break;
        case 3: // sunflower 
          tile.tileType = TILE_SUNFLOWER;
          tile.state = true;
          tile.color = YELLOW;
          tile.textureRec = (Rectangle){96, 16, TILESIZE, TILESIZE};
          break;
        case 4: // key 
          tile.tileType = TILE_KEY;
          tile.state = true;
          tile.color = GREEN;
          tile.textureRec = (Rectangle){48, 48, TILESIZE, TILESIZE};
          break;
        case 5: // teleport a 
          tile.tileType = TILE_TELEPORTA;
          tile.color = ORANGE;
          if(positionptr != NULL){
            tile.connectedTile.x = positionptr->x;
            tile.connectedTile.y = positionptr->y;
          }
          else tileptr = &game->tiles[i];
          tile.textureRec = (Rectangle){0, 96, TILESIZE, TILESIZE};
          break;
        case 6: // teleport b
          tile.tileType = TILE_TELEPORTB;
          tile.color = ORANGE;
          if(tileptr != NULL){
            tileptr->connectedTile.x = tile.position.x;
            tileptr->connectedTile.y = tile.position.y;
          }
          else positionptr = &game->tiles[i].position;
          tile.textureRec = (Rectangle){16, 96, TILESIZE, TILESIZE};
          break;
        case 7: // push block [DOWN]
          tile.tileType = TILE_PUSHBLOCK;
          tile.color = PURPLE;
          tile.state = true;
          tile.direction = (Vector2){0, 1};
          tile.textureRec = (Rectangle){0, 80, TILESIZE, TILESIZE};
          break;
        case 8: // push block [UP]
          tile.tileType = TILE_PUSHBLOCK;
          tile.color = PURPLE;
          tile.state = true;
          tile.direction = (Vector2){0, -1};
          tile.textureRec = (Rectangle){16, 80, TILESIZE, TILESIZE};
          break;
        case 10: // push block [RIGHT]
          tile.tileType = TILE_PUSHBLOCK;
          tile.color = PURPLE;
          tile.state = true;
          tile.direction = (Vector2){1, 0};
          tile.textureRec = (Rectangle){0, 64, TILESIZE, TILESIZE};
          break;
        case 11: // push block [LEFT]
          tile.tileType = TILE_PUSHBLOCK;
          tile.color = PURPLE;
          tile.state = true;
          tile.direction = (Vector2){-1, 0};
          tile.textureRec = (Rectangle){16, 64, TILESIZE, TILESIZE};
          break; 
        case 12: // door 
          tile.tileType = TILE_DOOR;
          tile.color = RAYWHITE;
          tile.state = true;
          tile.textureRec = (Rectangle){32, 48, TILESIZE, TILESIZE};
          break;
        // TODO: NOT YET IMPLEMENTED
        case 13: // locked door 
          tile.tileType = TILE_LOCKEDDOOR;
          tile.color = RAYWHITE;
          tile.state = false;
          tile.textureRec = (Rectangle){32, 48, TILESIZE, TILESIZE};
          break;
        case 14: // stars 
          tile.tileType = TILE_STAR;
          tile.state = true;
          tile.color = YELLOW;
          tile.textureRec = (Rectangle){64, 16, TILESIZE, TILESIZE};
          break;
        case 9: // player position 
          tile.tileType = TILE_FLOOR;
          game->player.position.x = tile.position.x;
          game->player.position.y = tile.position.y;
          game->player.grid.x = x;
          game->player.grid.y = y;
          game->player.targetPosition = (Vector2){0, 0};
          game->player.moving = false;
          game->player.isAlive = true;
          game->player.moveCount = moveCount;
          prevGrid = (Vector2){game->player.grid.x, game->player.grid.y};
          game->player.textureRec = (Rectangle){0, 16, TILESIZE, TILESIZE};
          //printf("position %f %f\n", game->player.position.x, game->player.position.y);
          break;
        case 15:
          tile.textureRec = (Rectangle){16, 0, TILESIZE, TILESIZE};
          tile.tileType = TILE_FLOOR;
          break;
        case 16:
          tile.textureRec = (Rectangle){32, 0, TILESIZE, TILESIZE};
          tile.tileType = TILE_FLOOR;
          break;
        case 17:
          tile.textureRec = (Rectangle){48, 0, TILESIZE, TILESIZE};
          tile.tileType = TILE_FLOOR;
          break;
        default:
          tile.tileType = TILE_FLOOR;
          break;
      }
      game->tiles[i] = tile;
    }
  }
}

void EmitCollectionParticles(Game *game, Vector2 source, Vector2 target, Color color, int32_t count){
  if(count <= 0) return;
  if(count > MAXCOLLECTIONPARTICLES) count = MAXCOLLECTIONPARTICLES;

  int32_t emitted = 0;
  for(int32_t i = 0; i < MAXCOLLECTIONPARTICLES && emitted < count; i++){
    CollectionParticle *particle = &game->collectionParticles.particles[i];
    if(particle->active) continue;

    particleRandomState = particleRandomState * 1664525u + 1013904223u;
    float angle = ((particleRandomState >> 8) & 0xffffu) * (2.0f * PI / 65535.0f);
    particleRandomState = particleRandomState * 1664525u + 1013904223u;
    float distance = 12.0f + ((particleRandomState >> 8) & 0xffu) * (18.0f / 255.0f);

    particle->active = true;
    particle->start = source;
    particle->burstOffset = (Vector2){cosf(angle) * distance, sinf(angle) * distance};
    particle->target = target;
    particle->age = 0.0f;
    particle->duration = 0.55f + ((float)(emitted % 4) * 0.035f);
    particle->size = 3.0f + (float)(emitted % 3);
    particle->color = color;
    emitted++;
  }
}

static void UpdateCollectionParticles(Game *game){
  float deltaTime = GetFrameTime();
  for(int32_t i = 0; i < MAXCOLLECTIONPARTICLES; i++){
    CollectionParticle *particle = &game->collectionParticles.particles[i];
    if(!particle->active) continue;

    particle->age += deltaTime;
    if(particle->age >= particle->duration) particle->active = false;
  }
}

static void DrawCollectionParticles(const Game *game){
  for(int32_t i = 0; i < MAXCOLLECTIONPARTICLES; i++){
    const CollectionParticle *particle = &game->collectionParticles.particles[i];
    if(!particle->active) continue;

    float progress = particle->age / particle->duration;
    float gatherProgress = progress * progress * (3.0f - 2.0f * progress);
    Vector2 burstPosition = {
      particle->start.x + particle->burstOffset.x,
      particle->start.y + particle->burstOffset.y
    };
    Vector2 position = {
      burstPosition.x + (particle->target.x - burstPosition.x) * gatherProgress,
      burstPosition.y + (particle->target.y - burstPosition.y) * gatherProgress
    };
    float alpha = (1.0f - progress) * 255.0f;
    Color color = particle->color;
    color.a = (unsigned char)alpha;

    DrawRectangleV((Vector2){position.x - particle->size / 2.0f, position.y - particle->size / 2.0f},
                   (Vector2){particle->size, particle->size}, color);
  }
}

static void DrawMap(Tile *tiles, Game *game){
  for(int32_t y=0;y<MAPHEIGHT;y++){
    for(int32_t x=0;x<MAPWIDTH;x++){
      int32_t i = y * MAPWIDTH + x;

      DrawTexturePro(
        game->texture, 
        tiles[i].textureRec, 
        (Rectangle){
          tiles[i].position.x, 
          tiles[i].position.y, 
          tiles[i].textureRec.width*TILESCALE, 
          tiles[i].textureRec.height*TILESCALE}, 
        (Vector2){0, 0}, 
        0.0f, 
        WHITE
      );

      //DrawRectangleLines(tiles[i].position.x, tiles[i].position.y, TILESIZE*TILESCALE, TILESIZE*TILESCALE, GRAY);
    }
  }
}

static bool CheckCollision(Rectangle rec1, Rectangle rec2){
  if(rec1.x == rec2.x && rec1.y == rec2.y && rec1.width == rec2.width && rec1.height == rec2.height) return true;
  return false;
}

static float GetMaxTransitionRadius(Vector2 center){
  float d1 = sqrtf((center.x - 0.0f)*(center.x - 0.0f) + (center.y - 0.0f)*(center.y - 0.0f));
  float d2 = sqrtf((center.x - SCREENWIDTH)*(center.x - SCREENWIDTH) + (center.y - 0.0f)*(center.y - 0.0f));
  float d3 = sqrtf((center.x - 0.0f)*(center.x - 0.0f) + (center.y - SCREENHEIGHT)*(center.y - SCREENHEIGHT));
  float d4 = sqrtf((center.x - SCREENWIDTH)*(center.x - SCREENWIDTH) + (center.y - SCREENHEIGHT)*(center.y - SCREENHEIGHT));
  return fmaxf(fmaxf(d1, d2), fmaxf(d3, d4));
}

static void StartTransition(SceneType scene, bool rMap, Vector2 center, Vector2 targetCenter){
  targetScene = scene;
  transition = true;
  resetMap = rMap;
  transitionDir = 1;
  transitionRadius = 0;
  transitionCenter = center;
  transitionTargetCenter = targetCenter;
  transitionMaxRadius = GetMaxTransitionRadius(center);
}

static void UpdateTiles(Game *game){
  for(int32_t y=0;y<MAPHEIGHT;y++){
    for(int32_t x=0;x<MAPWIDTH;x++){
      int32_t i = y * MAPWIDTH + x;

      Tile *tile = &game->tiles[i];

      switch(tile->tileType){
        default: break;
        case TILE_TRAP:
          tile->timer += GetFrameTime();
          if(tile->timer >= 4.5f && !tile->state) tile->textureRec.x = 80;
          if(tile->timer > 5){
            tile->state = !tile->state;
            tile->timer = 0;
            tile->color = (tile->state) ? RED : BLUE;
            tile->textureRec.x = (tile->state) ? 96 : 64;
            PlaySound(sfxs[2]);
          } 
          break;
        case TILE_PUSHBLOCK:
          if(tile->reloadTime > 0){
            tile->reloadTime -= GetFrameTime();
            if(tile->reloadTime <= 0){
              tile->textureRec.x -= 32;
            }
          }
          break;
        case TILE_SUNFLOWER:
          if(!tile->state){
            tile->reloadTime -= GetFrameTime();
            if(tile->reloadTime <= 0){
              tile->textureRec.x = 96;
              tile->textureRec.y = 16;
              tile->state = true;
            }
          }
          break;
      }
    }
  }
}

static void DrawTextWave(Font font, const char *text, Vector2 position, float fontSize, float spacing, Color color, float time, float amplitude, float frequency, float speed){
  Vector2 pos = position;

  for (int i = 0; text[i] != '\0'; i++){
    char str[2] = { text[i], '\0' };

    float offsetY = sinf(time * speed + i * frequency) * amplitude;

    DrawTextEx(
      font,
      str,
      (Vector2){ pos.x, pos.y + offsetY },
      fontSize,
      spacing,
      color
    );

    pos.x += MeasureTextEx(font, str, fontSize, spacing).x;
  }
}
