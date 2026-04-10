#include "raylib.h" //including raylibrary
#include "raymath.h" //for matri
#include <cmath>   //for f-abs
#include<fstream>   //filehandling for highscore

using namespace std;

enum Gamestate { MENU, PLAYING, EXIT, OVER }; //3 states we have(userdefined datatype)

//Function Declarations for game:
void Menu(Gamestate& state, int& selected,int width);
void Road(float road[], float Speed);
void Car(Vector3& pos, Model carmodel, float carSpeed);
void scoref(int &score,int highscore,float &scoreAcc,const float Speed);
void Traffic(Vector3 traffic[], float Speed, const int count);
int Collision(Vector3 &pos, Vector3 traffic[],const int count, float &scoreAcc, float &nmTimer);
void Gameover(Gamestate& state, int width, bool &restart, int& score, int &highscore);
void DrawBackground(Texture2D sky, int width);

int main()
{
    const int width = 1920;
    const int height = 1080;
    InitWindow(width, height, "Midnight Rush"); // initializes a window with a title
	InitAudioDevice(); //initialize audio device

    SetExitKey(KEY_NULL); // prevent accidental Esc exit

    SetTargetFPS(60); //setting our desired fps for the game

    //camera setup
	Camera3D camera = { 0 }; //predefined struct from raylib for camera configuration
    camera.position = { 0.0f, 2.0f, -5.0f };  // 5 behind and 2 above
    camera.target = { 0.0f, 0.0f, 0.0f };    // point to look at (here the player's car)
    camera.up = { 0.0f, 1.0f, 0.0f };        // defines up in the game, here positive Y axis is up
    camera.fovy = 60.0f;                     //field of view (kind of zoom level)
    camera.projection = CAMERA_PERSPECTIVE;  // perspective projection means things get smaller
    //as they are further away

    Gamestate state = MENU; //our first state
    int selected = 0;       // 0 = start game, 1=exit
	bool restart = false; //for restarting game

    //bg music:
    Music mmusic = LoadMusicStream("menu.mp3");
	Music gmusic = LoadMusicStream("drive.mp3");

	PlayMusicStream(mmusic);
            
    // carmodel:
    Model carmodel = LoadModel("car.glb");
    // rotate the car 90 degrees around Y so it faces forward (fix sideways):
    carmodel.transform = MatrixMultiply(carmodel.transform, MatrixRotateY(PI / 2));


    //loading an image
    Texture2D sky = LoadTexture("nightsky.jpg"); //background static image loaded once


    float Speed = 1.5f;   // units per second
    float road[5] = { 0.0f, 40.0f, 80.0f, 120.0f, 160.0f }; // Road segment positions along z-axis used inside gameloop:
    float SteerSpeed = 0.08f; // car steering speed
    float nmTimer = 0.0f; // for prolonging near miss message
    int score = 0;    //int for storing score
    float scoreAcc = 0.0f;  //for score calculation
	int highscore = 0; //for highscore tracking
    

	//filehandling for highscore:
	ifstream sfile;
	sfile.open("highscore.txt");  //opening file
    sfile >> highscore; // read highscore from file
    sfile.close(); // close the file after reading

    Vector3 pos{ 0.0f, 0.0f, 0.0f }; //pos vector for movement of car

    // Traffic setup:
    const int trafficCount = 5; // number of traffic cars

    //traffic car initialized with positions:
    Vector3 traffic[trafficCount] =
    {
        { 0.0f, 0.5f, -40.0f },             
        {  6.0f, 0.5f, 40.0f },
        { 3.0f, 0.5f, 80.0f },
        {  -3.0f, 0.5f, 120.0f },
        {  -6.0f, 0.5f, 160.0f }
    };

    while (!WindowShouldClose() && state != EXIT) //checking exit status
    {
		UpdateMusicStream(mmusic); //update music stream each frame
		UpdateMusicStream(gmusic); //update game music stream each frame

        if (state == MENU)
        {
            Menu(state, selected, width);
			if (!IsMusicStreamPlaying(mmusic))      //checking if menu music is playing
            {
                StopMusicStream(gmusic); //stop game music
                PlayMusicStream(mmusic); //play menu music
            }
		}

        BeginDrawing(); //start a new frame: or 2d rendering mode started
        ClearBackground(BLACK); //selecting menu colour

        if (state == PLAYING)
        {
            if (!IsMusicStreamPlaying(gmusic))
            {
            StopMusicStream(mmusic); //stop menu music
			PlayMusicStream(gmusic); //play game music
			}

            if(restart) //resetting positions if restarting
            {
                //reset car position
                pos = { 0.0f, 0.0f, 0.0f };
				score = 0;
				scoreAcc = 0.0f;   
                //reset traffic:
                for (int i = 0; i < trafficCount; i++)
                {
                    traffic[i].z = 40.0f * i;
                    traffic[i].x = GetRandomValue(-6, 6);
                }
                //reset flag
                restart = false;
			}
            // Dynamic speed scaling based on score:
            if (score >= 60 && score < 100)
            {
                Speed = 2.0f;
            }
            else if (score >=100 && score < 200)
            {
                Speed = 2.5f;
            }
            else if (score >= 200)
            {
                Speed = 3.0f;
            }
            else
            {
                Speed = 1.5f;
            }

            DrawBackground(sky, width); // Draw sky background

            //3D Drawing:
            BeginMode3D(camera); //3D rendering mode initiated with camera configured already
            // Drawing the road, car, and traffic:
            
            //draw road segments
            Road(road, Speed);  

            // Draw Car
            Car(pos, carmodel, SteerSpeed); 

            // Camera follows car left/right:
            camera.position.x = Lerp(camera.position.x, pos.x, 0.2f);  //interpolation , camere, car , interpolation factor
            camera.target.x = Lerp(camera.target.x, pos.x, 0.2f);


            // Update and draw traffic cars
            Traffic(traffic, Speed, trafficCount);

            //Collision check:
            int collVal = (Collision(pos, traffic, trafficCount, scoreAcc, nmTimer));

            if (collVal==1)
            {
                state = OVER; //GAMEOVER!
            }

            //terminate 3D mode:
            EndMode3D();

            //counter or score for the game rendering in 2d outside 3d mode/// near miss display:
            scoref(score,highscore, scoreAcc, Speed);   

            // condition for nearmiss:
            if(nmTimer>0.0f)
            {
                float alpha = nmTimer;

                // display feedback near center:
                DrawText("NEAR MISS!", (width / 2) - 150, 50, 30, Fade(GREEN,alpha));

                //Reduce timer:
                nmTimer -= GetFrameTime();
            }
        }

        //GAMEOVER! :
        if (state == OVER) 
        {
            Gameover(state, width, restart, score, highscore);
        }

        EndDrawing();//done with the frame and display changes 
    }
    
	UnloadMusicStream(mmusic); //unload music stream
	UnloadMusicStream(gmusic); //unload game music stream
	CloseAudioDevice(); //close audio device
    UnloadModel(carmodel); //close model

    return 0;
}

// Functions for game:
void Menu(Gamestate& state, int& selected,const int width) 
{
    // Handling menu input
    if (IsKeyPressed(KEY_DOWN))
        selected = (selected + 1) % 2; //keyboardkeyenums used
    if (IsKeyPressed(KEY_UP))
        selected = (selected + 1) % 2; //%2 for range in 0-1
    if (IsKeyPressed(KEY_ENTER)) 
    {
        if (selected == 0)
            state = PLAYING;
        else
            state = EXIT;
    }

    // Visual buttons (simple rectangles structs):
    Rectangle startBtn = { (float)(width / 2 - 120), 250, 240, 50 };  //x,y,wid,height
    Rectangle exitBtn = { (float)(width / 2 - 120), 320, 240, 50 };

    //Drawing Rectangle on the screen:
    DrawRectangleRec(startBtn, selected == 0 ? BLUE : GRAY);
    DrawRectangleRec(exitBtn, selected == 1 ? BLUE : GRAY);

    //Text on menu: 
    DrawText("== Midnight Rush ==", (width / 2) - 150, 150, 30, WHITE); //text,x,y,font,color
    DrawText("Start Game", startBtn.x + 40, startBtn.y + 10, 24, WHITE);
    DrawText("Exit", exitBtn.x + 90, exitBtn.y + 10, 24, WHITE);
    DrawText("By Mahad Mukhtar :)", (width / 2) - 200, width / 2 + 40, 40, DARKPURPLE);
}

void Road(float road[], float Speed) 
{
    for (int i = 0; i < 5; i++) 
    {
        road[i] -= Speed;   // Simulates moving road

        if (road[i] < -40.0f) //incase goes off screen
        {
            road[i] += 200.0f; // reset position to the back
        }
        //Road segment
        DrawCube({ 0.0f, 0.0f, road[i] }, 12.0f, 0.2f, 40.0f, BLACK);

        // Yellow road stripes:
        DrawCube({ 0.0f, 0.1f, road[i] }, 0.2f, 0.05f, 2.0f, YELLOW);
    }
}

void Car ( Vector3& pos,Model carmodel, float SteerSpeed ) 
{
    float currentSteer = SteerSpeed;        //temp variable

    if (IsKeyDown(KEY_SPACE))     //steering speed boost mechanic
    {
        currentSteer *= 2.0f;
    }

    if (IsKeyDown(KEY_D) || IsKeyDown(KEY_RIGHT)) 
    {
        //keyboard input for movement:
        pos.x -= currentSteer;      //steer speed

        if (pos.x <= -5.0f)     //incase outofbound:
            pos.x = -5.0f;
    }

    if (IsKeyDown(KEY_A) || IsKeyDown(KEY_LEFT)) 
    {
        pos.x += currentSteer;  //speed of horizontal movement
        //outofbounds condition:
        if (pos.x >= 5.0f)
            pos.x = 5.0f;
    }

    Vector3 drawPos = { pos.x, pos.y + 1.0f, pos.z }; //temp vector for car model

    //Drawing car model
    DrawModel(carmodel, drawPos, 0.68f, WHITE);  // mode, vector, scaling factor, tint
}

void scoref(int &score,int highscore,float &scoreAcc,const float Speed)
{
    //changes in score * speed * factor:
    scoreAcc +=(GetFrameTime()* Speed*0.75);     //float score for storing values

    score = int(scoreAcc);  //typecast to int for score display

    //Highscore display:
	DrawText(TextFormat("Highscore: %d", highscore), 250, 40, 30, GREEN);

    //Player Score:
    DrawText(TextFormat("Score: %d", score), 10, 40 ,30, YELLOW);

    //Controls:
    DrawText("A/Left -> Left , D/Right ->Right", 10, 80, 24, WHITE);

    //Special control:
    DrawText("Space for Faster Steering", 10, 110, 24, WHITE);
}   

void Traffic(Vector3 traffic[], float Speed, const int count)   
{
    for(int i=0; i < count; i++) 
    {
        // Move traffic towards player by changing z axis:
        traffic[i].z -= Speed; 

        // when traffic out of picture:
        if (traffic[i].z <= -40.0f) 
        {
            // Reset position to the back
            traffic[i].z += 200.0f; 

			//changing lane randomly:
			traffic[i].x = GetRandomValue(-6, 6); // 12.0 lane width so 12/2 = 6 apart from center
        }

		DrawCube(traffic[i], 1.2f, 0.6f, 2.0f, BLUE); // Draw traffic car, same w,h,l as player car
	}
}

int Collision(Vector3& pos, Vector3 traffic[], const int count, float &scoreAcc, float &nmTimer)
{
    for (int i = 0; i < count; i++)
    {
        float dx = fabs(pos.x - traffic[i].x);   //fabs for absolute value of floating point
        float dz = fabs(pos.z - traffic[i].z);  //fabs checks difference with dimensions of cube/car defined already

        // collision check with cube dimensions
        if (dx < 1.2f && dz < 2.0f)         //1.2f is width, 2.0f is length
        {
            return 1; //collision
        }
        // near miss condition:
        if (dx < 2.0f && dz < 3.0f)
        {
            scoreAcc += 0.5f; // bonus points for near miss
            nmTimer = 1.0f;         //near miss message delay
            return 2;
        }
    }
    return 0;   // no collision
}

void Gameover(Gamestate &state, int width, bool &restart, int &score, int &highscore)   
{
    //game over screen:
    Rectangle gOver = { ((float)width / 2) - 500, 250, 1080, 540 };         //x,y,width,height

    //Rectangle Drawn:
    DrawRectangleRec(gOver, BLUE); 

    DrawText("=== GAME OVER ===", (width / 2) - 200, 200, 40, RED);
    DrawText("Press R to Restart", (width / 2) - 180, 300, 30, RAYWHITE);
    DrawText("Press Enter to Exit to Menu", (width / 2) - 180, 350, 30, RAYWHITE);

    if(score>highscore) //checking for highscore
    {
		highscore = score; //updating highscore

        //filehandling for highscore:
        ofstream sfile; 
        sfile.open("highscore.txt"); //opening file
        sfile << score; //writing new highscore to file
        sfile.close(); //closing file

        //Displaying scores:
        DrawText(TextFormat("YOUR SCORE WAS: %d", score), (width / 2) - 180, 400, 30, YELLOW);
        DrawText("NEW HIGHSCORE!", (width / 2) - 180, 450, 30, GREEN);
	}
    else
    {
        DrawText(TextFormat("YOUR SCORE WAS: %d", score), (width / 2) - 180, 400, 30, YELLOW);
        DrawText(TextFormat("HIGH SCORE: %d", highscore), (width / 2) - 180, 450, 30, YELLOW);
    }

    if (IsKeyDown(KEY_R))           //Press r to restart
    {                        
        state = PLAYING;
        restart = true;
    }
    else if (IsKeyDown(KEY_ENTER))  //Press Enter to Go to menu
    {
        state = MENU;                  
        restart = true;
    }
}

void DrawBackground(Texture2D sky, int width) 
{
    //DT-EX used to fit image, white is tint color:
    DrawTextureEx(sky, { 0,0 }, 0.0f, (float)width / sky.width, WHITE); //tyepcast screen width
}