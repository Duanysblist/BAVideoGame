#include "bionic_apocalypse_player.h"
#include "bionic_apocalypse_enemy.h"
#include "bionic_apocalypse_renderer.h"
#include "bionic_apocalypse_battlelogic.h"
#include "bionic_apocalypse_constants.h"
#include "Scene.h"
#include "CollisionDetector.h"

#include <SDL.h>
#include <SDL_image.h>
#include <SDL_ttf.h>
#include <iostream>
#include <stdio.h>
#include <string>
#include <stdlib.h>

#ifdef __EMSCRIPTEN__
#include <emscripten.h>
#endif

enum GamePhase {
    PHASE_INTRO_CUTSCENE,
    PHASE_PLAYING,
    PHASE_INLINE_CUTSCENE,
    PHASE_ENDING_CUTSCENE,
    PHASE_DONE
};

struct GameState {
    // Movement flags
    bool moveUp = false;
    bool moveDown = false;
    bool moveRight = false;
    bool moveLeft = false;
    bool interacting = false;
    bool running = true;
    bool battling = false;
    bool help = false;
    bool map_display = false;

    int eCount = 0;
    bool finalCutsceneTrigger = false;
    bool hasBeenToLab = false;
    bool hasObtainedPower = false;
    bool hasObtainedFuse = false;
    bool hasObtainedWaste = false;

    int playerWalkCycle = 0;
    int runningEnemyIDcount = 0;
    bool ranOnce = false;

    CollisionDetector collisionDetector;
    Renderer renderer;

    Enemy *currentBattleEnemy;
    Player player;

    bool worldState = true;
    Battle curBattle;
    std::string curMove = "";
    int enemyDam = 0;
    int playerDam = 0;
    bool canMakeMove = true;
    bool firstMove = false;

    Scene map[MAP_ROWS][MAP_COLUMNS];

    int cur_time = 0;
    int mes_time = 0;

    std::vector<std::vector<Enemy *>> allEnemies;
    std::vector<Enemy *> enemiesInScene;
    int enemyCounter = 0;

    GamePhase phase = PHASE_INTRO_CUTSCENE;
    int inlineCutsceneTarget = 0;

    // Debounce for cutscene key presses
    bool cutsceneKeyWasDown = false;
};

// Forward declarations
void init_game(GameState &gs);
void main_loop_iteration(void *arg);
void handle_intro_cutscene(GameState &gs, SDL_Event &e);
void handle_playing(GameState &gs, SDL_Event &e);
void handle_inline_cutscene(GameState &gs, SDL_Event &e);
void handle_ending_cutscene(GameState &gs, SDL_Event &e);

void init_game(GameState &gs) {
    gs.renderer.window_startup();
    gs.player.setPlayerScreenPosition(100, 450);

    // set scene zone information
    gs.map[0][0].setSceneZone(1);
    gs.map[0][1].setSceneZone(1);
    gs.map[0][2].setSceneZone(1);
    gs.map[0][3].setSceneZone(1);
    gs.map[0][4].setSceneZone(1);
    gs.map[0][5].setSceneZone(2);
    gs.map[1][0].setSceneZone(1);
    gs.map[1][1].setSceneZone(1);
    gs.map[1][2].setSceneZone(1);
    gs.map[1][3].setSceneZone(1);
    gs.map[1][4].setSceneZone(2);
    gs.map[1][5].setSceneZone(2);
    gs.map[2][0].setSceneZone(1);
    gs.map[2][1].setSceneZone(1);
    gs.map[2][2].setSceneZone(1);
    gs.map[2][3].setSceneZone(2);
    gs.map[2][4].setSceneZone(2);
    gs.map[2][5].setSceneZone(2);
    gs.map[3][0].setSceneZone(0);
    gs.map[3][1].setSceneZone(1);
    gs.map[3][2].setSceneZone(1);
    gs.map[3][3].setSceneZone(2);
    gs.map[3][4].setSceneZone(2);
    gs.map[3][5].setSceneZone(2);
    gs.map[4][0].setSceneZone(0);
    gs.map[4][1].setSceneZone(0);
    gs.map[4][2].setSceneZone(4);
    gs.map[4][3].setSceneZone(2);
    gs.map[4][4].setSceneZone(2);
    gs.map[4][5].setSceneZone(2);
    gs.map[5][0].setSceneZone(0);
    gs.map[5][1].setSceneZone(0);
    gs.map[5][2].setSceneZone(3);
    gs.map[5][3].setSceneZone(3);
    gs.map[5][4].setSceneZone(2);
    gs.map[5][5].setSceneZone(3);
    gs.map[6][0].setSceneZone(0);
    gs.map[6][1].setSceneZone(0);
    gs.map[6][2].setSceneZone(3);
    gs.map[6][3].setSceneZone(3);
    gs.map[6][4].setSceneZone(3);
    gs.map[6][5].setSceneZone(3);
    gs.map[7][0].setSceneZone(3);
    gs.map[7][1].setSceneZone(3);
    gs.map[7][2].setSceneZone(3);
    gs.map[7][3].setSceneZone(3);
    gs.map[7][4].setSceneZone(3);
    gs.map[7][5].setSceneZone(3);

    // set info for each scene
    int sceneIDCounter = 0;
    for(int i = 0; i < MAP_ROWS; i++){
        for(int j = 0; j < MAP_COLUMNS; j++){
            gs.map[i][j].setSceneID(sceneIDCounter);
            gs.map[i][j].setSceneCategoryID(j);
            gs.map[i][j].createSceneLayout(10, 18);
            sceneIDCounter++;
        }
    }

    // set scene layouts to hardcoded layouts
    gs.map[0][0].setSceneLayout(layout_0_0);
    gs.map[1][0].setSceneLayout(layout_1_0);
    gs.map[2][0].setSceneLayout(layout_2_0);
    gs.map[3][0].setSceneLayout(layout_3_0);
    gs.map[4][0].setSceneLayout(layout_4_0);
    gs.map[5][0].setSceneLayout(layout_5_0);
    gs.map[6][0].setSceneLayout(layout_6_0);
    gs.map[7][0].setSceneLayout(layout_7_0);
    gs.map[0][1].setSceneLayout(layout_0_1);
    gs.map[1][1].setSceneLayout(layout_1_1);
    gs.map[2][1].setSceneLayout(layout_2_1);
    gs.map[3][1].setSceneLayout(layout_3_1);
    gs.map[4][1].setSceneLayout(layout_4_1);
    gs.map[5][1].setSceneLayout(layout_5_1);
    gs.map[6][1].setSceneLayout(layout_6_1);
    gs.map[7][1].setSceneLayout(layout_7_1);
    gs.map[0][2].setSceneLayout(layout_0_2);
    gs.map[1][2].setSceneLayout(layout_1_2);
    gs.map[2][2].setSceneLayout(layout_2_2);
    gs.map[3][2].setSceneLayout(layout_3_2);
    gs.map[4][2].setSceneLayout(north_unlocked);
    gs.map[5][2].setSceneLayout(layout_5_2);
    gs.map[6][2].setSceneLayout(layout_6_2);
    gs.map[7][2].setSceneLayout(layout_7_2);
    gs.map[0][3].setSceneLayout(layout_0_3);
    gs.map[1][3].setSceneLayout(layout_1_3);
    gs.map[2][3].setSceneLayout(layout_2_3);
    gs.map[3][3].setSceneLayout(layout_3_3);
    gs.map[4][3].setSceneLayout(layout_4_3);
    gs.map[5][3].setSceneLayout(layout_5_3);
    gs.map[6][3].setSceneLayout(layout_6_3);
    gs.map[7][3].setSceneLayout(layout_7_3);
    gs.map[0][4].setSceneLayout(layout_0_4);
    gs.map[1][4].setSceneLayout(layout_1_4);
    gs.map[2][4].setSceneLayout(layout_2_4);
    gs.map[3][4].setSceneLayout(layout_3_4);
    gs.map[4][4].setSceneLayout(layout_4_4);
    gs.map[5][4].setSceneLayout(layout_5_4);
    gs.map[6][4].setSceneLayout(layout_6_4);
    gs.map[7][4].setSceneLayout(layout_7_4);
    gs.map[0][5].setSceneLayout(layout_0_5);
    gs.map[1][5].setSceneLayout(layout_1_5);
    gs.map[2][5].setSceneLayout(layout_2_5);
    gs.map[3][5].setSceneLayout(layout_3_5);
    gs.map[4][5].setSceneLayout(layout_4_5);
    gs.map[5][5].setSceneLayout(layout_5_5);
    gs.map[6][5].setSceneLayout(layout_6_5);
    gs.map[7][5].setSceneLayout(layout_7_5);

    // increase probability of resource generation for some specific scenes
    gs.map[0][0].setResourceProbability(30);
    gs.map[0][1].setResourceProbability(40);
    gs.map[0][4].setResourceProbability(40);
    gs.map[0][5].setResourceProbability(30);
    gs.map[1][0].setResourceProbability(90);
    gs.map[5][3].setResourceProbability(40);
    gs.map[5][4].setResourceProbability(40);
    gs.map[7][0].setResourceProbability(20);
    gs.map[7][3].setResourceProbability(50);

    // randomly distribute resources in scene layouts
    for(int i = 0; i < MAP_ROWS; i++){
        for(int j = 0; j < MAP_COLUMNS; j++){
            gs.map[i][j].distributeResources();
        }
    }

    gs.cur_time = SDL_GetTicks();
    gs.mes_time = SDL_GetTicks();

    // set which scene the player starts in
    std::vector<int> screenIndex{6, 0};
    gs.player.setPlayerMapPosition(screenIndex);

    int sceneNumber = 0;

    // create a list of enemies
    for(int a = 0; a < MAP_ROWS; a++) {
        for(int b = 0; b < MAP_COLUMNS; b++) {
            sceneNumber++;
            std::vector<Enemy *> enemiesScene;
            for(int i = 0; i < gs.map[a][b].getSceneRows(); i++){
                for(int j = 0; j < gs.map[a][b].getSceneColumns(); j++){
                    int** theScene = gs.map[a][b].getSceneLayout();
                    if(theScene[i][j] == ENEMY_START) {
                        int* pixPos = gs.map[a][b].covertScenePosToPixels(i, j);
                        Enemy* newEnemy = new Enemy();
                        newEnemy->setPosX(pixPos[1]);
                        newEnemy->setPosY(pixPos[0]);
                        newEnemy->setStartLocation(pixPos[1], pixPos[0]);
                        newEnemy->setType((rand() % 3) - 1);
                        enemiesScene.push_back(newEnemy);
                        newEnemy->setID(gs.runningEnemyIDcount);
                        int* enemyEnd;
                        switch(gs.runningEnemyIDcount){
                            case 6:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 3);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 7:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(4, 8);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 8:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(5, 12);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 9:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 9);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 10:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(2, 16);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 17:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(4, 11);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 20:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(2, 8);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 22:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(4, 16);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 23:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 9);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 24:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(7, 1);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 27:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 5);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 31:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(5, 16);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 32:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(7, 14);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 33:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(1, 1);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 34:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(1, 11);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 35:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(5, 5);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 36:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(5, 16);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 37:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 16);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 40:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 10);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 41:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 1);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 42:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 5);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 44:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 15);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 45:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(2, 8);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 47:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(8, 12);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                            case 48:
                                enemyEnd = gs.map[a][b].covertScenePosToPixels(4, 2);
                                newEnemy->setEndLocation(enemyEnd[1], enemyEnd[0]);
                                break;
                        }
                        enemiesScene.push_back(newEnemy);
                        gs.runningEnemyIDcount++;
                    }
                }
            }
            gs.allEnemies.push_back(enemiesScene);
        }
    }

    gs.phase = PHASE_INTRO_CUTSCENE;
    gs.eCount = 0;
    gs.cutsceneKeyWasDown = false;
}

void handle_intro_cutscene(GameState &gs, SDL_Event &e) {
    while (SDL_PollEvent(&e) != 0) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_e && !gs.cutsceneKeyWasDown) {
                gs.cutsceneKeyWasDown = true;
                gs.eCount += 1;
            }
        }
        if (e.type == SDL_KEYUP) {
            if (e.key.keysym.sym == SDLK_e) {
                gs.cutsceneKeyWasDown = false;
            }
        }
    }

    if (gs.eCount >= CUTSCENE_INTRO) {
        gs.phase = PHASE_PLAYING;
        return;
    }

    gs.renderer.cutscene(gs.eCount);
    gs.renderer.renderer_present();
}

void handle_inline_cutscene(GameState &gs, SDL_Event &e) {
    // Stop player movement during cutscenes
    gs.moveDown = false;
    gs.moveUp = false;
    gs.moveRight = false;
    gs.moveLeft = false;

    while (SDL_PollEvent(&e) != 0) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_e && !gs.cutsceneKeyWasDown) {
                gs.cutsceneKeyWasDown = true;
                gs.eCount += 1;
            }
        }
        if (e.type == SDL_KEYUP) {
            if (e.key.keysym.sym == SDLK_e) {
                gs.cutsceneKeyWasDown = false;
            }
        }
    }

    if (gs.eCount >= gs.inlineCutsceneTarget) {
        gs.phase = PHASE_PLAYING;
        return;
    }

    gs.renderer.cutscene(gs.eCount);
    gs.renderer.renderer_present();
}

void handle_ending_cutscene(GameState &gs, SDL_Event &e) {
    while (SDL_PollEvent(&e) != 0) {
        if (e.type == SDL_KEYDOWN) {
            if (e.key.keysym.sym == SDLK_e && !gs.cutsceneKeyWasDown) {
                gs.cutsceneKeyWasDown = true;
                gs.eCount += 1;
            }
        }
        if (e.type == SDL_KEYUP) {
            if (e.key.keysym.sym == SDLK_e) {
                gs.cutsceneKeyWasDown = false;
            }
        }
    }

    if (gs.eCount >= CUTSCENE_END) {
        gs.phase = PHASE_DONE;
#ifdef __EMSCRIPTEN__
        emscripten_cancel_main_loop();
#endif
        return;
    }

    gs.renderer.cutscene(gs.eCount);
    gs.renderer.renderer_present();
}

void handle_playing(GameState &gs, SDL_Event &e) {
    // get delta t
    unsigned int dt = SDL_GetTicks() - gs.cur_time;
    gs.cur_time = SDL_GetTicks();

    // get player map location
    std::vector<int> currentVec = gs.player.getPlayerMapPosition();
    int x = currentVec.at(0);
    int y = currentVec.at(1);
    Scene currentScene = gs.map[x][y];
    gs.enemiesInScene = gs.allEnemies.at(currentScene.getSceneID());

    // if the player has all of the key resources and is at the lab, play the final scene
    if (gs.hasObtainedPower && gs.hasObtainedFuse && gs.hasObtainedWaste && x == 4 && y == 2) {
        gs.phase = PHASE_ENDING_CUTSCENE;
        gs.cutsceneKeyWasDown = false;
        return;
    }

    // Catalyst cutscene check (big battery)
    if (!gs.hasObtainedPower && gs.player.getKeyResource(0) == 1) {
        gs.hasObtainedPower = true;
        gs.map[4][2].setSceneLayout(east_unlocked);
        gs.inlineCutsceneTarget = CUTSCENE_POWER;
        gs.phase = PHASE_INLINE_CUTSCENE;
        gs.cutsceneKeyWasDown = false;
        // After cutscene returns, we need to move player back to lab.
        // We'll handle this by checking in main_loop after inline cutscene completes.
        return;
    }

    // Fuse cutscene check
    if (!gs.hasObtainedFuse && gs.player.getKeyResource(1) == 1) {
        gs.hasObtainedFuse = true;
        gs.map[4][2].setSceneLayout(layout_4_2);
        gs.inlineCutsceneTarget = CUTSCENE_FUSE;
        gs.phase = PHASE_INLINE_CUTSCENE;
        gs.cutsceneKeyWasDown = false;
        return;
    }

    // Waste cutscene check
    if (!gs.hasObtainedWaste && gs.player.getKeyResource(2) == 1) {
        gs.hasObtainedWaste = true;
        gs.inlineCutsceneTarget = CUTSCENE_NUCLEAR;
        gs.phase = PHASE_INLINE_CUTSCENE;
        gs.cutsceneKeyWasDown = false;
        return;
    }

    // Lab cutscene check
    if (gs.hasBeenToLab == false && x == 4 && y == 2) {
        gs.hasBeenToLab = true;
        gs.inlineCutsceneTarget = CUTSCENE_LAB;
        gs.phase = PHASE_INLINE_CUTSCENE;
        gs.cutsceneKeyWasDown = false;
        return;
    }

    // check if gamestate is in world
    if(gs.worldState) {
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_q) {
                    gs.running = false;
#ifdef __EMSCRIPTEN__
                    emscripten_cancel_main_loop();
#endif
                    return;
                }
                if (e.key.keysym.sym == SDLK_w) gs.moveUp = true;
                if (e.key.keysym.sym == SDLK_s) gs.moveDown = true;
                if (e.key.keysym.sym == SDLK_d) gs.moveRight = true;
                if (e.key.keysym.sym == SDLK_a) gs.moveLeft = true;
                if (e.key.keysym.sym == SDLK_h) gs.help = !gs.help;
                if (e.key.keysym.sym == SDLK_m) gs.map_display = !gs.map_display;
                if (e.key.keysym.sym == SDLK_b) {
                    if (gs.player.getResource(1) > 0) {
                        gs.player.setResource(1, -1);
                        gs.player.changePlayerHealth(5);
                    }
                }
                if (e.key.keysym.sym == SDLK_t) {
                    if (gs.player.getResource(1) > 0 && gs.player.getResource(4) > 0) {
                        gs.player.setResource(1, -1);
                        gs.player.setResource(4, -1);
                        gs.player.changePlayerHealth(15);
                    }
                }
            }

            if (e.type == SDL_KEYUP) {
                if (e.key.keysym.sym == SDLK_w) gs.moveUp = false;
                if (e.key.keysym.sym == SDLK_s) gs.moveDown = false;
                if (e.key.keysym.sym == SDLK_d) gs.moveRight = false;
                if (e.key.keysym.sym == SDLK_a) gs.moveLeft = false;
            }
        }

        // store screen positions
        int prevPlayerXPos = gs.player.getPlayerScreenPositionX();
        int prevPlayerYPos = gs.player.getPlayerScreenPositionY();

        if (gs.moveUp) gs.player.playerMoveUp(dt);
        if (gs.moveDown) gs.player.playerMoveDown(dt);
        if (gs.moveLeft) gs.player.playerMoveLeft(dt);
        if (gs.moveRight) gs.player.playerMoveRight(dt);

        // player walk cycle
        if (gs.moveUp || gs.moveDown || gs.moveLeft || gs.moveRight) {
            gs.playerWalkCycle++;
            if (gs.playerWalkCycle >= 20) {
                gs.player.setWalkingAnim(!gs.player.getWalkingAnim());
                gs.playerWalkCycle = 0;
            }
        } else {
            gs.player.setWalkingAnim(false);
            gs.playerWalkCycle = 0;
        }

        // check wall collision
        switch(gs.collisionDetector.playerWallCollision(gs.player, currentScene)) {
            case 0: break;
            case 1:
            case 2:
            case 3:
            case 4:
                gs.player.setPlayerScreenPosition(prevPlayerXPos, prevPlayerYPos);
                break;
        }

        // check if player is moving between scenes
        switch(gs.player.checkIfPlayerIsAtScreenBoundary()) {
            case 0: break;
            case 1:
                currentScene = gs.map[x-1][y];
                currentVec.at(0) = x - 1;
                gs.player.setPlayerMapPosition(currentVec);
                gs.player.setPlayerScreenPosition(gs.player.getPlayerScreenPositionX(), SCREEN_HEIGHT - BOTTOM_BAR_HEIGHT - PLAYER_HEIGHT);
                break;
            case 2:
                currentScene = gs.map[x][y + 1];
                currentVec.at(1) = y + 1;
                gs.player.setPlayerMapPosition(currentVec);
                gs.player.setPlayerScreenPosition(0, gs.player.getPlayerScreenPositionY());
                break;
            case 3:
                currentScene = gs.map[x + 1][y];
                currentVec.at(0) = x + 1;
                gs.player.setPlayerMapPosition(currentVec);
                gs.player.setPlayerScreenPosition(gs.player.getPlayerScreenPositionX(), 0);
                break;
            case 4:
                currentScene = gs.map[x][y - 1];
                currentVec.at(1) = y - 1;
                gs.player.setPlayerMapPosition(currentVec);
                gs.player.setPlayerScreenPosition(SCREEN_WIDTH - PLAYER_WIDTH, gs.player.getPlayerScreenPositionY());
                break;
        }
    }
    else { // in battle mode
        gs.moveUp = gs.moveDown = gs.moveLeft = gs.moveRight = false;
        if(gs.battling == false) {
            gs.curBattle.startNewBattle(gs.player, *gs.currentBattleEnemy);
            gs.battling = true;
        }
        while (SDL_PollEvent(&e) != 0) {
            if (e.type == SDL_KEYDOWN) {
                if (e.key.keysym.sym == SDLK_q) {
                    gs.running = false;
#ifdef __EMSCRIPTEN__
                    emscripten_cancel_main_loop();
#endif
                    return;
                }
                if (e.key.keysym.sym == SDLK_h) gs.help = !gs.help;
            }
            if (e.type == SDL_KEYUP) {
                int moveNum = -1;
                if (e.key.keysym.sym == SDLK_0) moveNum = 0;
                else if (e.key.keysym.sym == SDLK_1) moveNum = 1;
                else if (e.key.keysym.sym == SDLK_2) moveNum = 2;
                else if (e.key.keysym.sym == SDLK_3) moveNum = 3;
                else if (e.key.keysym.sym == SDLK_4) moveNum = 4;
                else if (e.key.keysym.sym == SDLK_5) moveNum = 5;
                else if (e.key.keysym.sym == SDLK_6) moveNum = 6;
                else if (e.key.keysym.sym == SDLK_7) moveNum = 7;
                else if (e.key.keysym.sym == SDLK_8) moveNum = 8;
                else if (e.key.keysym.sym == SDLK_9) moveNum = 9;
                else if (e.key.keysym.sym == SDLK_MINUS) moveNum = 10;
                else if (e.key.keysym.sym == SDLK_EQUALS) moveNum = 11;

                if (moveNum >= 0) {
                    bool can = gs.curBattle.setAttackingTrue(gs.player, moveNum);
                    if (can == false) {
                        gs.canMakeMove = false;
                        gs.mes_time = SDL_GetTicks();
                    } else {
                        gs.canMakeMove = true;
                        gs.firstMove = true;
                    }
                }
            }
        }
        gs.currentBattleEnemy->setHealth(gs.curBattle.getEnemyHP());
        gs.curBattle.checkAvailableMoves(gs.player);

        gs.curMove = gs.curBattle.getCurMove();
        gs.enemyDam = gs.curBattle.getEnemyDamage();
        gs.playerDam = gs.curBattle.getPlayerDamage();

        if(gs.curBattle.getStatus() == false) {
            gs.worldState = true;
            gs.battling = false;
            gs.firstMove = false;
            if (gs.curBattle.getWin()) {
                gs.currentBattleEnemy->setAlive(false);
            } else {
                // Reset game on loss
                gs.map[4][2].setSceneLayout(north_unlocked);
                gs.map[6][0].setSceneLayout(layout_6_0);
                gs.map[0][0].setSceneLayout(layout_0_0);
                gs.map[3][5].setSceneLayout(layout_3_5);
                gs.map[5][5].setSceneLayout(layout_5_5);
                gs.map[3][0].setSceneLayout(layout_3_0);
                gs.map[4][0].setSceneLayout(layout_4_0);
                gs.map[5][0].setSceneLayout(layout_5_0);
                gs.map[6][0].setSceneLayout(layout_6_0);
                gs.map[4][1].setSceneLayout(layout_4_1);
                gs.map[5][1].setSceneLayout(layout_5_1);
                gs.map[6][1].setSceneLayout(layout_6_1);
                for(int i = 0; i < MAP_ROWS; i++){
                    for(int j = 0; j < MAP_COLUMNS; j++){
                        gs.map[i][j].distributeResources();
                    }
                }
                for (int i = 0; i < (int)gs.allEnemies.size(); i++) {
                    for (int j = 0; j < (int)gs.allEnemies.at(i).size(); j++) {
                        gs.allEnemies.at(i).at(j)->setAlive(true);
                        gs.allEnemies.at(i).at(j)->setHealth(gs.allEnemies.at(i).at(j)->getMaxHealth());
                    }
                }
                gs.eCount = 4;
                gs.hasBeenToLab = false;
                gs.hasObtainedPower = false;
                gs.hasObtainedFuse = false;
                gs.hasObtainedWaste = false;
                std::vector<int> screenIndex{6, 0};
                gs.player.setPlayerMapPosition(screenIndex);
                gs.player.setPlayerScreenPosition(100, 450);
                gs.player.setPlayerHealth(MAX_HEALTH);
                gs.player.resetResources();
            }
        }
    }

    // check if player is touching a resource
    gs.collisionDetector.playerResourceCollision(gs.player, currentScene);

    // check if player hit enemy
    for(int a = 0; a < (int)gs.enemiesInScene.size(); a++) {
        if(gs.enemiesInScene.at(a)->getEndLocationX() != 900) {
            if(gs.worldState) {
                gs.enemiesInScene.at(a)->update(dt);
            }
        }
        if(gs.collisionDetector.playerEnemyCollision(gs.player, *gs.enemiesInScene.at(a)) && gs.enemiesInScene.at(a)->getAlive()){
            gs.worldState = false;
            gs.currentBattleEnemy = gs.enemiesInScene.at(a);
            break;
        }
    }

    // render everything
    gs.renderer.window_clear();
    gs.renderer.window_update(gs.player, gs.worldState, currentScene);

    if(gs.worldState) {
        for(int i = 0; i < (int)gs.enemiesInScene.size(); i++){
            if(gs.enemiesInScene.at(i)->getAlive()) {
                gs.renderer.drawEnemy(*gs.enemiesInScene.at(i), gs.worldState);
            }
        }
    } else {
        if(gs.currentBattleEnemy->getAlive()) {
            gs.renderer.drawEnemy(*gs.currentBattleEnemy, gs.worldState);
        }
    }

    if(gs.firstMove && gs.canMakeMove) {
        gs.renderer.drawBattleMessages(gs.curMove, gs.enemyDam, gs.playerDam);
    }

    if(gs.cur_time >= (gs.mes_time + 3000)) {
        gs.canMakeMove = true;
    }

    if(gs.canMakeMove == false){
        gs.renderer.drawCantUseMove();
    }

    if (gs.help) {
        gs.renderer.drawHelpScreen();
    }
    if (gs.map_display) {
        gs.renderer.drawMap(gs.player.getPlayerMapPosition());
    }

    gs.renderer.renderer_present();
}

// Track state for post-cutscene actions
static bool pendingPowerReturn = false;
static bool pendingFuseReturn = false;
static bool pendingLabReturn = false;

void main_loop_iteration(void *arg) {
    GameState &gs = *(GameState *)arg;
    SDL_Event e;

    switch (gs.phase) {
        case PHASE_INTRO_CUTSCENE:
            handle_intro_cutscene(gs, e);
            break;

        case PHASE_INLINE_CUTSCENE:
            handle_inline_cutscene(gs, e);
            // Check if cutscene just finished and we need post-cutscene actions
            if (gs.phase == PHASE_PLAYING) {
                // After power cutscene, move player back to lab
                if (gs.inlineCutsceneTarget == CUTSCENE_POWER) {
                    gs.player.setPlayerMapPosition({4, 2});
                    gs.player.setPlayerScreenPosition(10, (SCREEN_HEIGHT-BOTTOM_BAR_HEIGHT)/2);
                }
                // After fuse cutscene, move player back to lab
                else if (gs.inlineCutsceneTarget == CUTSCENE_FUSE) {
                    gs.player.setPlayerMapPosition({4, 2});
                    gs.player.setPlayerScreenPosition(10, (SCREEN_HEIGHT-BOTTOM_BAR_HEIGHT)/2);
                }
                // After lab cutscene, move player slightly right
                else if (gs.inlineCutsceneTarget == CUTSCENE_LAB) {
                    gs.player.setPlayerScreenPosition(10, gs.player.getPlayerScreenPositionY());
                }
                // Nuclear waste cutscene: no position change needed
            }
            break;

        case PHASE_PLAYING:
            handle_playing(gs, e);
            break;

        case PHASE_ENDING_CUTSCENE:
            handle_ending_cutscene(gs, e);
            break;

        case PHASE_DONE:
#ifdef __EMSCRIPTEN__
            emscripten_cancel_main_loop();
#endif
            break;
    }
}

int main(int argc, char *argv[]) {
    GameState gs;
    init_game(gs);

#ifdef __EMSCRIPTEN__
    emscripten_set_main_loop_arg(main_loop_iteration, &gs, 0, 1);
#else
    while (gs.running && gs.phase != PHASE_DONE) {
        main_loop_iteration(&gs);
    }
#endif

    return 0;
}
