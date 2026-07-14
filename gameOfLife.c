#include <raylib.h>
#include <stdlib.h>
#include <stdio.h>
#include <time.h>
#include <math.h>
#include "raymath.h"

#define RAYGUI_IMPLEMENTATION
#include "raygui.h"

// ================================================
// Definitions and structures
// ================================================

#define ROWS 200
#define COLS 200

typedef enum {
    RUN = 0,
    PAUSE = 1,
    DRAW = 2
} simulationMode;

typedef struct {
    int x, y;
} gridPos;

// ================================================
// Little helper functions
// ================================================

int neighbourCount(int grid[ROWS][COLS], int x, int y) {
    int neighbours = grid[x-1][y] + grid[x-1][y+1] + grid[x][y+1] + grid[x+1][y+1] + grid[x+1][y] + grid[x+1][y-1] + grid[x][y-1] + grid[x-1][y-1];
    return neighbours;
}

gridPos getPositionUnderCursor(Camera2D camera, int gameheight, int gamewidth) {

    Vector2 mousePos = GetScreenToWorld2D(GetMousePosition(), camera);
    mousePos = (Vector2) {(mousePos.x*COLS)/gamewidth, (mousePos.y*ROWS)/gameheight};
    gridPos mouseGridPos = (gridPos) {mousePos.x, mousePos.y};

    //printf("Mouse grid position: (%d, %d) \n", mouseGridPos.x, mouseGridPos.y);
    //fflush(stdout);
    if (mouseGridPos.x > 199) {
        mouseGridPos.x = 199;
    }
    if (mouseGridPos.x < 0) {
        mouseGridPos.x = 0;
    }
    if (mouseGridPos.y > 199) {
        mouseGridPos.y = 199;
    }
    if (mouseGridPos.y < 0) {
        mouseGridPos.y = 0;
    }
    return mouseGridPos;
}



void updateLoop(int gridPast[ROWS][COLS], int gridNew[ROWS][COLS]) {
    for (int i = 1; i < ROWS-1; i++) {
        for (int j = 1; j < COLS-1; j++) {
            int neighbours = neighbourCount(gridPast,i,j);
            // Check if the cell is alive
            if (gridPast[i][j] == 1) {
                    // Dies of loneliness, as it has too few neighbours
                    if (neighbours < 2) {
                        gridNew[i][j] = 0;
                    }
                    // Dies from overcrowding, too many neighbours
                    else if (neighbours > 3) {
                        gridNew[i][j] = 0;
                    }
                    // Survives as it has 2-3 neighbours
                    else {
                        gridNew[i][j] = 1;
                    }
                }
            else if (gridPast[i][j] == 0 && neighbours == 3) {
                gridNew[i][j] = 1;
            }
            else if (gridPast[i][j] == 0) {
                gridNew[i][j] = 0;
            }
            else { 
                printf("Non-binary value detected: (%d) at location (%d, %d) \n", gridPast[i][j], i, j); 
                exit(1);
            }
        }
    }
}

void renderGrid(int (*grid)[ROWS][COLS], int gameWidth, int gameHeight, Camera2D camera) {

    double pixelXSeperation = (double) gameWidth / ROWS;
    double pixelYSeperation = (double) gameHeight / COLS;

    // Find the bounds of the screen, so that only the visual area of the screen is rendered.
    Vector2 topLeft = GetScreenToWorld2D((Vector2) {0.0,0.0}, camera);
    Vector2 topRight = GetScreenToWorld2D((Vector2) {GetScreenWidth(),0.0}, camera);
    Vector2 bottomLeft = GetScreenToWorld2D((Vector2) {0.0,gameHeight}, camera);

    // clamped x values
    topLeft.x = fmaxf(0.0, (int) (topLeft.x * COLS)/gameWidth);
    topRight.x = fminf((int)(topRight.x + 3)*COLS/gameWidth,COLS);

    // clamped y values
    topLeft.y = fmaxf(0.0, (int) (topRight.y * ROWS)/gameHeight);
    bottomLeft.y = fminf((int)((bottomLeft.y+3) * ROWS)/gameHeight,ROWS);

    for (int i = (int) topLeft.x; i < (int) topRight.x; i++) { 
        for (int j = (int) topLeft.y; j < (int) bottomLeft.y; j++) {
            int leftEdge = (i * gameWidth) / COLS;
            int rightEdge = ((i+1) * gameWidth) / COLS;
            int width = rightEdge - leftEdge;

            int topEdge = (j * gameHeight) / ROWS;
            int bottomEdge = ((j+1) * gameHeight) / ROWS;
            int height = bottomEdge - topEdge;
            if ((*grid)[i][j] == 1) {
                DrawRectangle(i*pixelXSeperation, j*pixelYSeperation, width, height, RED);
            }
            else {
                DrawRectangle(i*pixelXSeperation, j*pixelYSeperation, width, height, BLUE);
            }

        }
    }

    int pixelWidth = (gameWidth/COLS);
    int pixelHeight = (gameHeight/ROWS);

    // Turm camera.zoom into an integer

    Color gridColor = BLACK;
    bool gridRender = true;
    int farOut = 1;

    if (camera.zoom > 1.5f) {
        gridColor = BLACK;
        gridRender = true;
    } 
    else if (camera.zoom < 1.5f && camera.zoom > 1.0f) {
        gridColor = DARKGRAY;
        gridRender = true;
    }
    else {
        //gridRender = false;
        if (camera.zoom < 0.75f) {
            farOut = 2;
        }
        if (camera.zoom < 0.5f) {
            farOut = 3;
        }
        if (camera.zoom < 0.35f) {
            farOut = 4;
        }
        if (camera.zoom < 0.2) {
            gridRender = false;
        }
    }
    

    if (gridRender == true) {
        // Horizontal grid lines
        for (int i = (int) topLeft.y; i < (int) bottomLeft.y; i+=farOut) {
            DrawLine(0,pixelHeight*i, gameWidth, pixelHeight*i, gridColor);
        }
    
        // Vertical grid lines
        for (int j = (int) topLeft.x; j < (int) topRight.x; j+=farOut) {
            DrawLine(j*pixelWidth, 0, j*pixelWidth, gameHeight, gridColor);
        }
    }
}

void spawnFunc(int (*grid)[ROWS][COLS], int x, int y, int shape) {
    if (shape == 0) {
        printf("R-Pentomino spawned. \n");
        (*grid)[x+1][y] = 1;
        (*grid)[x+2][y] = 1;
        (*grid)[x][y+1] = 1;
        (*grid)[x+1][y+1] = 1;
        (*grid)[x+1][y+2] = 1;
    }
}

void drawGUI(int tStep, int gameHeight, int* mode) {
    int screenWidth = GetScreenWidth();
    int screenHeight = GetScreenHeight();
    int GUIHeight = screenHeight - gameHeight;
    int GUIWidth = GetScreenWidth();

    DrawRectangle(0,gameHeight,screenWidth,screenHeight-gameHeight, DARKGRAY);
    int lineWidth = 10;
    DrawRectangle(0,gameHeight-(lineWidth/2),screenWidth,lineWidth,BLACK);


    // Current time step data.
    char stepText[50];
    snprintf(stepText, sizeof(stepText), "Current tStep: %d", tStep);
    DrawText(stepText, GUIWidth/10, gameHeight + (0.2 * GUIHeight), 30, RED);

    // Current stats data.
    char gridSizeText[50];
    snprintf(gridSizeText, sizeof(gridSizeText), "Grid size: %d x %d", ROWS, COLS);
    DrawText(gridSizeText, GUIWidth/10, gameHeight + (0.4 * GUIHeight), 30, RED);

    // Draw buttons

    int GUIMiddleHeight = (GetScreenHeight() + gameHeight)/2;

    int toggleIconHeight = 60;
    Rectangle toggleGroup = (Rectangle) {500,GUIMiddleHeight - (toggleIconHeight/2),toggleIconHeight,toggleIconHeight};


    GuiToggleGroup(toggleGroup, "run;pause;draw",mode);


    

}

int main() {

    int grid1[ROWS][COLS];
    int grid2[ROWS][COLS];

    for (int i = 0; i < ROWS; i++) {
        for (int j = 0; j < COLS; j++) {
            grid1[i][j] = 0;
            grid2[i][j] = 0;
        }
    }

    int activeGrid = 0;
    int tStep = 0;

    int mode = PAUSE; // starting mode is paused
    int frameCount = 0;

    const int screenWidth = 800;
    const int screenHeight = 800;

    const int gameHeight = 600;
    const int gameWidth = 600;

    InitWindow(screenWidth, screenHeight, "Window Title");
    Camera2D camera = { 0 };
    camera.zoom = 1.0f;

    // Camera centering

    camera.offset = (Vector2) {screenWidth/2.0, screenHeight/2.0};
    camera.target = (Vector2) {gameWidth/2.0, gameHeight/2.0};

    spawnFunc(&grid1, ROWS/2, COLS/2, 0);
    //printf("Grid value: \n \n %d \n \n", grid1[21][21]);



    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        frameCount++;

        // GUI update;

        // Screen panning 

        if (IsMouseButtonDown(MOUSE_BUTTON_LEFT)){
            Vector2 delta = (Vector2) {GetMouseDelta().x/camera.zoom, GetMouseDelta().y/camera.zoom};
            camera.target = (Vector2) {camera.target.x - delta.x, camera.target.y - delta.y};
        }

        // Zooming in and out

        float wheel = GetMouseWheelMove();
        //printf("Wheel stats: (%f) \n", wheel);

        if (wheel != 0.0) {
            float scale = 0.2f*wheel;

            // Make the zoom function zoom in at the point where the mouse is aiming at
            Vector2 mouseScreenPos = GetScreenToWorld2D(GetMousePosition(), camera);
            //printf("Mouse screen position: (%f, %f) \n", mouseScreenPos.x, mouseScreenPos.y);
            //fflush(stdout);


            camera.offset = GetMousePosition();
            camera.target = mouseScreenPos;
            camera.zoom = Clamp(expf(logf(camera.zoom)+scale), 0.125f, 64.0f);
            
        }

        BeginDrawing();

            ClearBackground(GRAY);
            BeginMode2D(camera);

            getPositionUnderCursor(camera, gameHeight, gameWidth);
 
            if (activeGrid == 0) {
                renderGrid(&grid1,gameWidth,gameHeight,camera);   
            }
            else {
                renderGrid(&grid2,gameWidth,gameHeight,camera);
            }
            if (IsKeyPressed(KEY_SPACE)) {
                printf("Camera zoom: %f \n", camera.zoom);
            }
            if (mode == RUN && frameCount%10 == 0) {
                if (activeGrid == 1) {
                    updateLoop(grid1, grid2);
                    activeGrid = 0;
                }
                else {
                    updateLoop(grid2, grid1);
                    activeGrid = 1;
                }
                tStep++;

            }

            if (mode == DRAW && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {

                gridPos gPos = getPositionUnderCursor(camera,gameHeight,gameWidth); 
                printf("Mouse position (%d, %d) \n", gPos.x, gPos.y);
                
                int cell;
                if (activeGrid == 0) {
                    cell = grid1[gPos.x][gPos.y];
                    if (cell == 0) {
                        grid1[gPos.x][gPos.y] = 1;
                    } 
                    else {
                        grid1[gPos.x][gPos.y] = 0;
                    }
                }
                else {
                    cell = grid2[gPos.x][gPos.y];
                    if (cell == 0) {
                        grid2[gPos.x][gPos.y] = 1;
                    } 
                    else {
                        grid2[gPos.x][gPos.y] = 0;
                    }
                }


                printf("Cell (%d) \n", cell);
                fflush(stdout); 

            }
            

        
            EndMode2D();

            //updateLoop(grid);

            //DrawRectangle(200, 200, pixelWidth, pixelHeight, BLUE);
            
            //DrawText("GameOfLife!", 100, 100, 50, BLACK);
            drawGUI(tStep, gameHeight, &mode);

        EndDrawing();
    }

    return 0;
}