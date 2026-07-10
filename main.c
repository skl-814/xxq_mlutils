// a small game(raylib)
// 
// author: skl,u202540270
//
// based on the example code "keyplay.c"(the version i modified to add edge detection at class).
//
// GAME RULE:
// there's two players.player1 is a red retangle,player2 is a blue circle.
// player1 can use arrow keys to move,while player2 using WASD to move.
// when the player presssed the special key,they are in attract mode
// (for player1,it's key "P",for player2,it's "E")
// if one of the players successfully attract the another while the another one wasn't in the attract mode,he or shee will win the game.
// if both the player were in attract mode,it's a draw.
// if no one were in attract mode,they will just squeeze each other (i do't suggest you to do it, as there's only limited space for them (have you heared the sound when they were squeezing?) )
// ( then please press key "Q" to exit the game,or press esc,which might continue it (a bug?hun...) ),
//		

// features:
// 1. sound support for better experience
// 2. self polished collision detection (using simple maths)
// 		(  for circle and retangle,as ididn't knew raylib providing it when i am writing this code ( CheckCollisionCircleRec() )  )
// 3. edge detection and small hint (sound and bg color change)
// 4. winner screen (multi-scene support)
// 5. using GNU make to build as i use VScode,which might be complex to config the json files.

// to do
// 1. fix the continuous play of sound_wall after edge detection
// 2. add partile effect when a player sucessfully attracted the another

// note: the sound effect is from my computer's files.

#include "raylib.h"
// #include <stdio.h>
// #include <stdlib.h>
#include <math.h>

// data structures
typedef struct {
	int x;
	int y;
	float r;
	Color color;
	// int width;
	// int height;
} circle;

typedef struct {
	Sound *sounds;
	int sounds_num;

} loadedres;

// helper functions
void freeres(loadedres *res) {
	// sound resources
	for (int i=0;i<res->sounds_num;i++) {
		UnloadSound(res->sounds[i]);
	}
	CloseAudioDevice();
}


int hascollision(int x1,int y1,int w1,int h1,
    int x2,int y2,int w2,int h2) {
		
		if (x1+w1>=x2-w2||x2+w2>=x1-w1||y1+h1>=y2-h2||y2+h2>=y1-h1) {
			return 1;
		}
		return 0;
	}

int hascollisionRC(const Rectangle player1,const circle player2) {
	double d1 = pow(player1.x-player2.x,2) + pow(player1.y-player2.y,2);
	double d2 = pow(player1.x+player1.width-player2.x,2) + pow(player1.y-player2.y,2);
	double d3 = pow(player1.x-player2.x,2) + pow(player1.y+player1.height-player2.y,2);
	double d4 = pow(player1.x+player1.width-player2.x,2) + pow(player1.y+player1.height-player2.y,2);

	if (d1<=player2.r*player2.r||d2<=player2.r*player2.r||d3<=player2.r*player2.r||d4<=player2.r*player2.r) {
		return 1;
	}
	return 0;
}

void showwinner(const int winnerflag,loadedres* res) {
	while(!WindowShouldClose()) {

		BeginDrawing();

		ClearBackground(RAYWHITE);
		if (winnerflag == 1) {
			DrawText("Draw!", GetScreenWidth()/2-15*10, GetScreenHeight()/2, 20, GREEN);
		} else if (winnerflag == 2) {
			DrawText("Player 2 wins!", GetScreenWidth()/2-12*10, GetScreenHeight()/2, 20, BLUE);
		} else if (winnerflag == 3) {
			DrawText("Player 1 wins!", GetScreenWidth()/2-12*10, GetScreenHeight()/2, 20, RED);
		}
		//																						 -2*50
		DrawText("Press Q to exit", GetScreenWidth()/2-12*10, GetScreenHeight()/2-50, 20, BLACK);
		// DrawText("(or press esc twice)", GetScreenWidth()/2-12*10, GetScreenHeight()/2-50, 18, BLACK);

		EndDrawing();

	
		if (IsKeyDown(KEY_Q)||IsKeyDown(KEY_ESCAPE)) {
			freeres(res);
			CloseWindow();
		}

	}
}

void reset_state(Rectangle* player1, circle* player2) { // flush to the initial state

	BeginDrawing();

	DrawRectangle(10, 10, 28, 20, WHITE);
	DrawText("No one wins,please try again", 10, 10, 20, BLACK);
			
	player1->x = 100;
	player1->y = 100;
	player2->x = 200;
	player2->y = 200;

	EndDrawing();

	WaitTime(2);

	return;
}

void set_random_state(Rectangle* player1,circle* player2) {
	while (hascollisionRC(*player1,*player2)) {
		player1->x = GetRandomValue(10,GetScreenWidth()-player1->width-10);
		player1->y = GetRandomValue(10,GetScreenHeight()-player1->height-10);
		player2->x = GetRandomValue(10,GetScreenWidth()-player2->r-10);
		player2->y = GetRandomValue(10,GetScreenHeight()-player2->r-10);
	}
}

int main() 
{
	const int winHeight = 800;
	const int winWidth = 450;
	InitWindow(winHeight,winWidth, "Hello Game");// init the window
	SetTargetFPS(60);

	InitAudioDevice();
	Sound sound_wall = LoadSound("./res/Marble_Wall.wav");
	Sound sound_collision1 = LoadSound("./res/Marble_Peg.wav");
	Sound sound_collision2 = LoadSound("./res/Marble_Ceiling.wav");
	Sound sound_sth = LoadSound("./res/lineDelete_17_6.wav");
    
	Sound sounds[] = {sound_wall,sound_collision1,sound_collision2,sound_sth};
	loadedres res = {
		sounds,
		4
	};

	Rectangle player1 = {100, 100, 50, 50};
	
	circle player2 = {
		200,200,25.0f,
		BLUE,//{100,100,100,255},
	};
	
	int winnerflag = 0;
	
	int speed = 5;
	Color bgColor = RAYWHITE;
	while(!WindowShouldClose()) {
		
		if(IsKeyDown(KEY_LEFT))  player1.x -= speed;
		if(IsKeyDown(KEY_RIGHT)) player1.x += speed;
		if(IsKeyDown(KEY_UP))    player1.y -= speed;
		if(IsKeyDown(KEY_DOWN))  player1.y += speed;
		
		if(IsKeyDown(KEY_A)) player2.x -= speed;
		if(IsKeyDown(KEY_D)) player2.x += speed;
		if(IsKeyDown(KEY_W)) player2.y -= speed;
		if(IsKeyDown(KEY_S)) player2.y += speed;
		
		if (player1.x<=0&&IsKeyDown((KEY_LEFT))) {
			player1.x = 0;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);
			
		} else if (player1.y<=0&&IsKeyDown(KEY_UP)) {
			player1.y = 0;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);

		} else if(player1.x>=winHeight-player1.width&&IsKeyDown(KEY_RIGHT)) {
			player1.x = winHeight-player1.width;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);
			
		} else if (player1.y>=winWidth-player1.height&&IsKeyDown(KEY_DOWN)) {
			player1.y = winWidth-player1.height;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);
			
		 } //else {
		// 	bgColor = RAYWHITE;
		// }
		else 
		if (player2.x-player2.r<=0&&IsKeyDown(KEY_A)) {
			player2.x = player2.r;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);

		} else if (player2.y-player2.r<=0&&IsKeyDown(KEY_W)) {
			player2.y = player2.r;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);

		} else if(player2.x>=winHeight-player2.r&&IsKeyDown(KEY_D)) {
			player2.x = winHeight-player2.r;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);

		} else if (player2.y>=winWidth-player2.r&&IsKeyDown(KEY_S)) {
			player2.y = winWidth-player2.r;
			bgColor = DARKGRAY;
			PlaySound(sound_wall);

		} else {
			bgColor = RAYWHITE;
		}
		
		if (hascollisionRC(player1,player2)) {
			if (IsKeyDown(KEY_E)&&IsKeyDown(KEY_P)) {
				PlaySound(sound_collision1);
				winnerflag = 1;
				// reset_state(&player1,&player2);
				showwinner(winnerflag, &res); // note: we exit here
			} else if (IsKeyDown(KEY_E)) {
				PlaySound(sound_collision2);
				winnerflag = 2;
				// reset_state(&player1,&player2);
				showwinner(winnerflag, &res); // note: we exit here
			} else if (IsKeyDown(KEY_P)) {
				PlaySound(sound_collision2);
				winnerflag = 3;
				// reset_state(&player1,&player2);
				showwinner(winnerflag, &res); // note: we exit here
			} else {
				PlaySound(sound_sth);
				// reset_state(&player1,&player2);
				winnerflag = 0;
				
			}
			bgColor = DARKGRAY;
			
		}
		
		BeginDrawing();
		ClearBackground(bgColor);
		

		DrawRectangleRec(player1, RED);
		DrawCircle(player2.x,player2.y,player2.r,player2.color);
		
		EndDrawing();
	}
}
