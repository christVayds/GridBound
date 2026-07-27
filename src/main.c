/*
*   Project name: GridBound 
*   Author: Christian Vaydal / Yanji Games
*
*   Contrubutors:
*     Pixel-Artist: frankuwil
*     SFX artis: Jake
*     Music composer: Sol Roach
*
*   Project Started: July 2026
*   Style: 2D topdown puzzle game for the GMTK Game Jam 2026
*/

#include <raylib.h>
#include <stdint.h>

#include "game.h"
//#include <emscripten/emscripten.h>

Game game;

static void UpdateGameLoop(void);

int main(){
  InitWindow(SCREENWIDTH, SCREENHEIGHT, "GridBound");
  SetTargetFPS(MAXFPS);

  //SetExitKey(KEY_NULL); 
  
  // ------------------
  //  AUDIO 
  // ------------------
  InitAudioDevice();
 
  // ------------------
  //  GAME 
  // ------------------
  InitGame(&game);
  // initialize map data
  InitMap(&game);

  // ------------------
  //  EXE
  // ------------------
  while(!WindowShouldClose()){
    UpdateGameLoop();
  }

  // ------------------
  //  LOOP FOR WEBASM
  // ------------------
  //emscripten_set_main_loop(UpdateGameLoop, 0, 1);

  CloseAudioDevice(); 
  CloseWindow();
  return 0;
}

static void UpdateGameLoop(void){
  // INPUT SCENE 
  GetInputGame(&game);

  // UPDATE SCENE
  UpdateGame(&game);
 
  BeginDrawing();

  // clear backgound
  ClearBackground(BGCOLOR);

  // DRAW SCENE 
  DrawGame(&game);

  EndDrawing();

}
