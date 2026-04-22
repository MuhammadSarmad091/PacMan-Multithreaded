#include <iostream>
#include <SFML/Graphics.hpp>
#include <string>
#include <pthread.h>
#include <X11/Xlib.h>
#include <cmath>
#include <unistd.h>
#include <time.h>
#include <semaphore.h>

using namespace std;
using namespace sf;


//Shared Board and variables
bool paused=false;
bool gameRunning=true;
const int board_height = 30;
const int board_width = 30;
const int keys_num = 4;
const int ghost_num = 4;
int score=0;
int lives=3;
int power_pellets_num=4;
int power_pellets_eaten=0;
int ghostOutX = 590;
int ghostOutY = 480;
int coinsNum=300;

//Ghost boost
int numBoosts=1;  //We have only one boost
bool turn=0;    //Only 2 ghosts can ask for boost
Clock boostTime;
bool intrest[2];
int boostGhostNum;

//Player Respawn
Clock playerSpawnClock;


const int runSemSize=5;
bool powerUped=false;
Clock powerupClock;
pthread_mutex_t mutex = PTHREAD_MUTEX_INITIALIZER;
sem_t playerGhostSem;
sem_t ghostSem[keys_num];  // 2 Keys and 2 Exit Permits
sem_t runSem[runSemSize];
sem_t pelletRespawnSem;
sem_t gameStartSem;
sem_t endGameSem;
sem_t boostSem;
bool acquired[ghost_num];
pthread_t uitid, gtid0, gtid1, gtid2, gtid3;
//440 600
    int maze[30][30] = 
     {{1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1},
        {1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 0, 0, 0, 0, 3, 3, 0, 0, 0, 0, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 0, 0, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 0, 0, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3},
        {1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 3, 3, 3, 3, 3, 3, 3, 3, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 1, 1, 0, 1},
        {1, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 1},
        {1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1},
        {1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 0, 1, 1, 1},
        {1, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 1},
        {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1},
        {1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1, 1, 0, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 0, 1},
        {1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1, 1, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 0, 1},
        {1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1, 1}};


struct Pacman
{
    Sprite sprite;
    Vector2f playerPos;
    Texture textureRight;
    Texture textureUp;
    Texture textureLeft;
    Texture textureDown;
    Texture textureEat;
    Texture textureEatUp;
    Texture textureEatRight;
    Texture textureEatDown;
    Texture textureEatLeft;
    float playerSpeed;
    Pacman()
    {
        textureRight.loadFromFile("pngs/pacman.png");
        textureDown.loadFromFile("pngs/pacman2.png");
        textureUp.loadFromFile("pngs/pacman3.png");
        textureLeft.loadFromFile("pngs/pacman4.png");
        textureEat.loadFromFile("pngs/pacmanEat.png");
        textureEatLeft.loadFromFile("pngs/pacmanEatLeft.png");
        textureEatRight.loadFromFile("pngs/pacmanEatRight.png");
        textureEatUp.loadFromFile("pngs/pacmanEatUp.png");
        textureEatDown.loadFromFile("pngs/pacmanEatDown.png");
        sprite.setTexture(textureRight);
        playerPos.x=40;
        playerPos.y=40;
        playerSpeed=0.04;
    }
};

struct Ghost
{
    Sprite sprite;
    Vector2f ghostPos;
    Vector2f startPos;
    Texture* textureRight;    //Add more if you have
    Texture* textureLeft;
    Texture* textureUp;
    Texture* textureDown;
    Texture* textureFrighten;
    float ghostSpeed;
    bool frightened;
    bool roaming;

    void initialize(Texture* right, Texture* left, Texture*up, Texture* down, Texture*frighten, int x, int y)
    {
        this->textureRight=right;
        this->textureLeft=left;
        this->textureUp=up;
        this->textureDown=down;
        this->textureFrighten=frighten;
        this->sprite.setTexture(*textureDown);
        this->ghostPos.x=x;
        this->ghostPos.y=y;
        this->startPos.x=x;
        this->startPos.y=y;
        this->sprite.setPosition(x,y);
        frightened=false;
        this->ghostSpeed=0.1;
        this->sprite.setScale(0.25,0.25);
        roaming=false;
    }
    void frightenGhost()
    {
        this->sprite.setTexture(*textureFrighten);
        if(this->roaming)
        {
        this->ghostPos.x = round(this->ghostPos.x);
        this->ghostPos.y = round(this->ghostPos.y);
        this->sprite.setPosition(this->ghostPos);
        }

        this->ghostSpeed-=0.05;
        this->frightened=true;
    }

    void normalizeGhost()
    {
        this->sprite.setTexture(*textureDown);
        this->ghostSpeed+=0.05;
        if(this->roaming)
        {
            this->ghostPos.x = round(this->ghostPos.x);
            this->ghostPos.y = round(this->ghostPos.y);
            this->sprite.setPosition(this->ghostPos);
        }
        this->frightened=false;
    }
};
struct PowerPellet
{
    CircleShape pellet;
    bool eaten;
    bool canBeEaten;
    PowerPellet()
    {
        pellet.setRadius(13);
        bool placed=false;
        do
        {
            int x=rand()%30;
            int y=rand()%30;
            if(maze[x][y]==0 || maze[x][y]==-1)
            {
                placed=true;
                pellet.setPosition(y*40+5, x*40+5);
                if(maze[x][y]==0)
                {
                    maze[x][y]=-1;
                    coinsNum--;
                }
            }
        } while (!placed);
        pellet.setFillColor(Color(230,160,100));
        canBeEaten=true;
        eaten=false;
    }
    void respawn()
    {
        bool placed=false;
        do
        {
            int x=rand()%30;
            int y=rand()%30;
            if(maze[x][y]==0 || maze[x][y]==-1)
            {
                placed=true;
                pellet.setPosition(y*40 + 5, x*40 + 5);
                if(maze[x][y]==0)
                {
                    maze[x][y]=-1;
                    coinsNum--;
                }
            }
        } while (!placed);
        this->eaten=false;
        this->canBeEaten=true;
    }
    void checkNenable()
    {
        if(!this->eaten)
        {
            this->canBeEaten=true;
        }
    }
};

PowerPellet* powerPellets;

//Structure for passing arguments to threads
struct Argument
{
    RenderWindow* window;
    Pacman* player;
    Ghost* ghosts;
    int ghostNum;
    Argument()
    {
        player=nullptr;
        ghosts=nullptr;
    }
    Argument(RenderWindow*w , Pacman* p, Ghost* g, int gNum=0)
    {
        this->window=w;
        this->player=p;
        this->ghosts=g;
        this->ghostNum=gNum;
    }
};

struct Key
{
    Sprite sprite;
    Texture* texture;
    bool picked;
    void initialize(Texture* tex, float x, float y)
    {
        this->texture = tex;
        this->sprite.setTexture(*tex);
        this->sprite.setPosition(Vector2f(x,y));
        this->picked=false;
    }
};
Key* keys;

//Functions
void moveGhost(Ghost& ghost, int& movement)
{
    switch(movement)
    {
        case 0:
            ghost.ghostPos.y -= ghost.ghostSpeed;
            break;
        case 1:
            ghost.ghostPos.x += ghost.ghostSpeed;
            break;
        case 2:
            ghost.ghostPos.y += ghost.ghostSpeed;
            break;
        case 3:
            ghost.ghostPos.x -= ghost.ghostSpeed;
            break;
    }
}

int oppositeDirection(int& movement)
{
    switch(movement)
    {
        case 0:
            return 2;
            break;
        case 1:
            return 3;
            break;
        case 2:
            return 0;
            break;
        case 3:
            return 1;
            break;
    }
}
void pickKey(Ghost& ghost, Key& key)
{
    Clock clock;
    sf::Time time;
    float xDist = key.sprite.getPosition().x - ghost.sprite.getPosition().x;
    float yDist = key.sprite.getPosition().y - ghost.sprite.getPosition().y;
    //add mutex if needed

    //while(!key.picked)
    while(!(round(ghost.ghostPos.x)==round(key.sprite.getPosition().x) && round(ghost.ghostPos.y)==round(key.sprite.getPosition().y)))
    {
        while(paused);
        ghost.ghostPos.x+=(xDist*0.01);
        ghost.ghostPos.y+=(yDist*0.01);
        ghost.sprite.move(xDist*0.01,yDist*0.01);
        clock.restart();
        time = clock.getElapsedTime();
        while(time.asMilliseconds()<10)
        {
            time = clock.getElapsedTime();
        }
    }

    key.picked=true;

    while(!(round(ghost.ghostPos.x)==round(ghost.startPos.x) && round(ghost.ghostPos.y)==round(ghost.startPos.y)))
    {  
        while(paused);
        ghost.ghostPos.x-=(xDist*(0.01));
        ghost.ghostPos.y-=(yDist*(0.01));
        ghost.sprite.move(xDist*(-0.01),yDist*(-0.01));
        clock.restart();
        time = clock.getElapsedTime();
        while(time.asMilliseconds()<10)
        {
            time = clock.getElapsedTime();
        }
    }


};
void goOut(Ghost& ghost)
{
    Clock clock;
    sf::Time time;
    float xDist = ghostOutX - ghost.sprite.getPosition().x;
    //cout<<xDist<<endl;
    float yDist = ghostOutY - ghost.sprite.getPosition().y;
    while(round(ghost.sprite.getPosition().x)!=round(ghost.startPos.x+xDist))
    {
        while(paused);
        ghost.sprite.move(xDist*0.01,0);
        clock.restart();
        time = clock.getElapsedTime();
        while(time.asMilliseconds()<10)
        {
            time = clock.getElapsedTime();
        }
        //cout<<ghost.sprite.getPosition().x<<endl;
    }

    while(round(ghost.sprite.getPosition().y)!=round(ghost.startPos.y+yDist))
    {
        while(paused);
        ghost.sprite.move(0,yDist*0.01);
        clock.restart();
        time = clock.getElapsedTime();
        while(time.asMilliseconds()<10)
        {
            time = clock.getElapsedTime();
        }
    }

    ghost.ghostPos.x = ghost.sprite.getPosition().x;
    ghost.ghostPos.y = ghost.sprite.getPosition().y;

}

void changeMoveDirectionGhost(Ghost& ghost,int direction)
{
    if(powerUped)
    {
        return;
    }
    switch(direction)
    {
        case 0:
            ghost.sprite.setTexture(*ghost.textureUp);
            break;
        case 1:
            ghost.sprite.setTexture(*ghost.textureRight);
            break;
        case 2:
            ghost.sprite.setTexture(*ghost.textureDown);
            break;
        case 3:
            ghost.sprite.setTexture(*ghost.textureLeft);
            break;
        default:
            break;           
    }
}

int calculateCoins()
{
    int count=0;
    for(int i=0;i<board_height;i++)
    {
        for(int j=0;j<board_width;j++)
        {
            if (maze[i][j]==0)
                count++;
        }
    }
    return count;
}



void* uiThreadFun(void* arg)
{
    Clock eatClock;
    sf::Time time;
    RenderWindow* window = ((Argument*)arg)->window;
    Pacman* player = ((Argument*)arg)->player;
    Ghost* ghosts = (((Argument*)arg)->ghosts);
    string movement="right";
    bool changed=false;
    bool locked=false;
    bool eat=false;
    int eatTurn=0;

    //Menu
    Texture menuTexture;
    menuTexture.loadFromFile("menunew.png");
    Sprite menu;
    menu.setTexture(menuTexture);
    menu.setPosition(150,150);
    //menu.setScale(1.5,1.5);
    //menu.setScale(1.2,1.5);
    sf::Font font;
    if(!font.loadFromFile("pngs/Arcade.ttf"))
    {
        cout<<"Font not found";
    }
    sf::Text text;
    text.setFont(font);
    text.setString("Press Enter to start the game!!");
    text.setCharacterSize(24);
    text.setFillColor(Color(250,250,0,250));
    text.setPosition(225,1000);
    Clock fontTime;
    int x=250;
    bool downFlag=false;

    while(window->isOpen())
    {
        Event e;
        while(window->pollEvent(e))
        {
            if(e.type == Event::Closed)
            {
                gameRunning=false;
                window->close();
                sem_post(&gameStartSem);
                return NULL;
            }
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::Enter))
        {
            //Animation
            Sprite g1;
            Sprite g2;
            Sprite g3;
            Sprite g4;
            Texture t1;
            Texture t2;
            Texture t3;
            Texture t4;
            text.setFillColor(Color(250,250,0,0));
            t1.loadFromFile("pngs/redGhostRight.png");
            t2.loadFromFile("pngs/orangeGhostLeft.png");
            t3.loadFromFile("pngs/pinkGhostRight.png");
            t4.loadFromFile("pngs/blueGhostLeft.png");
            g1.setTexture(t1);
            g2.setTexture(t2);
            g3.setTexture(t3);
            g4.setTexture(t4);
            g1.setScale(0.25,0.25);
            g2.setScale(0.25,0.25);
            g3.setScale(0.25,0.25);
            g4.setScale(0.25,0.25);
            g1.setPosition(-10,920);
            g2.setPosition(1210,960);
            g3.setPosition(-10,1000);
            g4.setPosition(1210,1040);
            bool toExit=false;
            fontTime.restart();
            do
            {
                time=fontTime.getElapsedTime();
                while(time.asMicroseconds()<1)
                {
                    time=fontTime.getElapsedTime();
                }
                    g1.move(2,0);
                    g2.move(-2,0);
                    g3.move(2,0);
                    g4.move(-2,0);
                    window->clear();
                    window->draw(menu);
                    window->draw(g1);
                    window->draw(g2);
                    window->draw(g3);
                    window->draw(g4);
                    window->display();
                    if(g1.getPosition().x>=1230)
                        toExit=true;
                    fontTime.restart();
            } while (!toExit);
            break;
        }
        window->clear(sf::Color::Black);
        window->draw(menu);
        time=fontTime.getElapsedTime();
        if(time.asMilliseconds()>10)
        {
            if(downFlag)
            {
                x-=5;
                text.setFillColor(Color(250,250,0,x));
                if(x==0)
                {
                    downFlag=false;
                }
            }
            else
            {
                x+=5;
                text.setFillColor(Color(250,250,0,x));
                if(x==250)
                {
                    downFlag=true;
                }
            }
            fontTime.restart();
        }
        window->draw(text);
        window->display();
    }
    sem_post(&gameStartSem);




    //Player Logic
    while(gameRunning)
    {
        while(paused);
        eat=false;
        changed=false;
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::W)) 
        {  
            player->playerPos.x = (round(player->playerPos.x*100))/100;
            player->playerPos.y = (round(player->playerPos.y*100))/100;
        	double tempY = (player->playerPos.y / 40.0);
            int nextPosY = (int)ceil(tempY) - 1;
            double tempX = (player->playerPos.x/40.0);
            if (nextPosY >= 0 && maze[nextPosY][int(tempX)] != 1 && maze[nextPosY][(int)ceil(tempX)]!=1) {
                player->playerPos.y -= player->playerSpeed;
                if(movement!="up")
                {
                    if(eatTurn==0)
                        player->sprite.setTexture(player->textureUp);
                    else if(eatTurn==1)
                        player->sprite.setTexture(player->textureEatUp);
                    movement="up";
                }
                changed=true;
            }
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::S)) {
            player->playerPos.x = (round(player->playerPos.x*100))/100;
            player->playerPos.y = (round(player->playerPos.y*100))/100;
            int nextPosY = int(player->playerPos.y / 40.0) + 1;
            double tempX = player->playerPos.x/40.0;
            if (nextPosY < board_height && maze[nextPosY][(int)tempX] != 1 && maze[nextPosY][(int)ceil(tempX)] !=1) {
                player->playerPos.y += player->playerSpeed;
                if(movement!="down")
                {
                    if(!eatTurn)
                        player->sprite.setTexture(player->textureDown);
                    else if(eatTurn==1)
                        player->sprite.setTexture(player->textureEatDown);
                    movement="down";
                }
                changed=true;
            }
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::A)) {
            player->playerPos.x = (round(player->playerPos.x*100))/100;
            player->playerPos.y = (round(player->playerPos.y*100))/100;
        	double temp = (player->playerPos.x/40.0);
            int nextPosX = (int)ceil(temp)-1;
            double tempY = player->playerPos.y/40.0;
            if (nextPosX >= 0 && maze[int(tempY)][nextPosX] != 1 && maze[(int)ceil(tempY)][nextPosX]!=1) {
                player->playerPos.x -= (player->playerSpeed);
                if(movement!="left")
                {
                    if(eatTurn==0) 
                        player->sprite.setTexture(player->textureLeft);
                    else if(eatTurn==1)
                        player->sprite.setTexture(player->textureEatLeft);
                    movement="left";
                }
                changed=true;
            }
        }
        if (sf::Keyboard::isKeyPressed(sf::Keyboard::D)) 
        {
            player->playerPos.x = (round(player->playerPos.x*100))/100;
            player->playerPos.y = (round(player->playerPos.y*100))/100;
            int nextPosX = int(player->playerPos.x/ 40.0) + 1;
            double tempY = (player->playerPos.y/40.0);
            if (nextPosX < board_width && maze[(int)ceil(tempY)][nextPosX] !=1 && maze[(int)tempY][nextPosX] != 1) 
            {
               player->playerPos.x += (player->playerSpeed);
               if(movement!="right")
                {
                    if(eatTurn==0)
                        player->sprite.setTexture(player->textureRight);
                    else if(eatTurn==1)
                        player->sprite.setTexture(player->textureEatRight);
                    movement="right";
                }
                changed=true;
            }
        }

        if(changed==true)
        {
        sem_wait(&playerGhostSem);
        //Collision with ghost
        for(int i=0;i<4;i++)
        {
            if(ghosts[i].roaming && player->sprite.getGlobalBounds().intersects(ghosts[i].sprite.getGlobalBounds()))
            {
                sf::Time time = playerSpawnClock.getElapsedTime();
                if(!powerUped)
                {
                    if(time.asSeconds()>3)
                    {
                    player->playerPos.x=40;
                    player->playerPos.y=40;
                    player->sprite.setPosition(player->playerPos);
                    playerSpawnClock.restart();
                    lives--;
                    }
                }
                else
                {
                score+=10;
                eat=true;
                ghosts[i].ghostPos.x=ghosts[i].startPos.x;
                ghosts[i].ghostPos.y=ghosts[i].startPos.y;
                ghosts[i].sprite.setPosition(ghosts[i].ghostPos);
                ghosts[i].roaming=false;
                keys[i].picked=false;
                keys[(i+1)%ghost_num].picked=false;
                acquired[i]=false;
                if(!powerUped)
                    ghosts[i].sprite.setTexture(*ghosts[i].textureDown);
                sem_post(&ghostSem[i]);
                sem_post(&ghostSem[(i+1)%ghost_num]);
                }
            }
        }
        sem_post(&playerGhostSem);
        sem_wait(&pelletRespawnSem);
        //Coin collection
        if(maze[(int)(player->playerPos.y/40.0)][(int)(player->playerPos.x/40.0)] == 0)
        {
            eat=true;
            score+=1;
            maze[(int)(player->playerPos.y/40.0)][(int)(player->playerPos.x/40.0)] = -1;
            coinsNum--;
        }
        sem_post(&pelletRespawnSem);

        //Collision with powerPellet

        for(int i=0;i<power_pellets_num;i++)
        {
            if(!powerPellets[i].eaten && !powerUped)
            {
                if(player->sprite.getGlobalBounds().intersects(powerPellets[i].pellet.getGlobalBounds()))
                {
                    powerPellets[i].eaten=true;
                    powerUped = true;
                    eat=true;
                    //player->sprite.setTexture(player->textureEat);
                    //eatClock.restart();
                    score+=5;

                    sem_wait(&pelletRespawnSem);
                    power_pellets_eaten++;
                    sem_post(&pelletRespawnSem);

                    for(int i=0;i<ghost_num;i++)
                    {
                        ghosts[i].frightenGhost();
                    }
                    powerupClock.restart();
                    break;
                }
            }
        }

        // Update player position
        }

        time = eatClock.getElapsedTime();
        if(eatTurn==2)
        {
            if(time.asMilliseconds()>50)
            {
                eatTurn=0;
                if(movement=="up")
                    player->sprite.setTexture(player->textureUp);
                else if(movement=="right")
                    player->sprite.setTexture(player->textureRight);
                else if(movement=="left")
                    player->sprite.setTexture(player->textureLeft);
                else
                    player->sprite.setTexture(player->textureDown);
                eatClock.restart();
            }
        } 
        else if(eatTurn==0)
        {
            if(time.asMilliseconds()>50 && eat)
            {
                eatTurn=1;
                if(movement=="up")
                    player->sprite.setTexture(player->textureEatUp);
                else if(movement=="right")
                    player->sprite.setTexture(player->textureEatRight);
                else if(movement=="down")
                    player->sprite.setTexture(player->textureEatDown);
                else
                    player->sprite.setTexture(player->textureEatLeft);
                eatClock.restart();
            }
        }
        else
        {
            if(time.asMilliseconds()>50)
            {
                eatTurn=2;
                player->sprite.setTexture(player->textureEat);
                eatClock.restart();
            }
        }

        player->sprite.setPosition(player->playerPos);
        //pthread_mutex_unlock(&mutex);
    }

    if(!window->isOpen())
    {
        sem_post(&endGameSem);
        return NULL;
    }
    //End Screen
    Text Score;
    Score.setFont(font);
    int tempScore=0;
    Score.setString("Score : "+to_string(tempScore));
    Score.setCharacterSize(40);
    Score.setFillColor(Color::Yellow);
    Score.setPosition(400,650);
    eatClock.restart();
    while(window->isOpen())
    {
        Event e;
        while(window->pollEvent(e))
        {
            if(e.type == Event::Closed)
            {
                window->close();
                sem_post(&endGameSem);
                return NULL;
            }
        }
        if(Keyboard::isKeyPressed(Keyboard::Enter))
        {
            window->close();
            sem_post(&endGameSem);
            pthread_exit(NULL);
        }
        window->clear(Color::Black);
        window->draw(Score);
        window->display();
        time=eatClock.getElapsedTime();
        if(time.asMicroseconds()>10 && tempScore<score)
        {
            tempScore++;
            Score.setString("Score : "+to_string(tempScore));
        }
    }

    sem_post(&endGameSem);
    pthread_exit(NULL);
}

void* ghostThreadFun(void* arg)
{
    //Movement
    // 0 -> Up
    // 1 -> Right
    // 2 -> Down
    // 4 -> Left
    RenderWindow* window = ((Argument*)arg)->window;
    Pacman* player = ((Argument*)arg)->player;
    Ghost* ghosts = (((Argument*)arg)->ghosts);
    bool canMove[4];
    bool moved=false;
    int currentDirection=3;
    int opposite;
    int nextPosX;
    int nextPosY;
    double tempX;
    double tempY;
    int ghostNum=((Argument*)arg)->ghostNum;
    bool changedDirection;
    Clock clock;
    Clock boostGhostClock;
    sf::Time time;
    int rf=100;

    while(gameRunning)
    {
        //Add the key permit code here
        while(paused);
        if(!acquired[ghostNum])
        {
        if(ghostNum%2!=0)
        {
            sem_wait(&(ghostSem[(ghostNum+1)%ghost_num]));
            pickKey(ghosts[ghostNum],keys[(ghostNum+1)%ghost_num]);
            sem_wait(&(ghostSem[ghostNum]));
            pickKey(ghosts[ghostNum],keys[ghostNum]);
            goOut(ghosts[ghostNum]);
            ghosts[ghostNum].roaming=true;
            acquired[ghostNum]=true;    
        }
        else
        {
            sem_wait(&(ghostSem[ghostNum]));
            pickKey(ghosts[ghostNum],keys[ghostNum]);
            sem_wait(&(ghostSem[(ghostNum+1)%ghost_num]));
            pickKey(ghosts[ghostNum],keys[(ghostNum+1)%ghost_num]);
            goOut(ghosts[ghostNum]);
            ghosts[ghostNum].roaming=true;
            acquired[ghostNum]=true;
        }
        }
        clock.restart();
        time=clock.getElapsedTime();
        while(time.asMicroseconds()<650)
        {
            time=clock.getElapsedTime();
        }
        //Acuqiring boost
        sf::Time timeBoost = boostGhostClock.getElapsedTime();
        if(ghostNum%2==0 && timeBoost.asSeconds()>10)   //Even ghosts get speed boost
        {
            sem_wait(&boostSem);
            int otherNum = (ghostNum==0)?1:0;
            int myNum = (ghostNum==0)?0:1;
            intrest[myNum]=true;
            if(numBoosts!=0 && !(intrest[otherNum] && turn==otherNum) && !powerUped)    //Boost is available
            {
                turn=otherNum;
                numBoosts--;
                ghosts[ghostNum].ghostSpeed+=0.1;
                boostGhostClock.restart();
                boostTime.restart();
                intrest[myNum]=false;
                boostGhostNum=ghostNum;
                ghosts[ghostNum].ghostPos.x = round(ghosts[ghostNum].ghostPos.x);
                ghosts[ghostNum].ghostPos.y = round(ghosts[ghostNum].ghostPos.y);
                ghosts[ghostNum].sprite.setPosition(ghosts[ghostNum].ghostPos);
            }
            sem_post(&boostSem);
        }

        //Code ends here
        for(int i=0;i<4;i++)
        {
            canMove[i]=false;
        }
        bool changedDirection=false;
        moved=false;
        opposite=oppositeDirection(currentDirection);

        ghosts[ghostNum].ghostPos.x = (round(ghosts[ghostNum].ghostPos.x*rf))/rf;
        ghosts[ghostNum].ghostPos.y = (round(ghosts[ghostNum].ghostPos.y*rf))/rf;

        //Can move Up
        nextPosY = (int)ceil(ghosts[ghostNum].ghostPos.y / 40.0) - 1;
        tempX = (ghosts[ghostNum].ghostPos.x/40.0);
        if (nextPosY >= 0 && maze[nextPosY][int(tempX)] != 1 && maze[nextPosY][(int)ceil(tempX)]!=1) 
        {
            canMove[0] = true;
        }

        //Can move Down
        nextPosY = int(ghosts[ghostNum].ghostPos.y / 40.0) + 1;
        tempX = ghosts[ghostNum].ghostPos.x/40.0;
        if (nextPosY < board_height && maze[nextPosY][(int)tempX] != 1 && maze[nextPosY][(int)ceil(tempX)] !=1) 
        {
            canMove[2] = true;
        }

        //Can move Left
        nextPosX = (int)ceil(ghosts[ghostNum].ghostPos.x/40.0)-1;
        tempY = ghosts[ghostNum].ghostPos.y/40.0;
        if (nextPosX >= 0 && maze[int(tempY)][nextPosX] != 1 && maze[(int)ceil(tempY)][nextPosX]!=1) 
        {
            canMove[3] = true;
        }

        //Can move Right
        nextPosX = int(ghosts[ghostNum].ghostPos.x/ 40.0) + 1;
        tempY = (ghosts[ghostNum].ghostPos.y/40.0);
        if (nextPosX < board_width && maze[(int)ceil(tempY)][nextPosX] !=1 && maze[(int)tempY][nextPosX] != 1) 
        {
           canMove[1] = true;
        }
        //Movement
        int m[2];
        int size=0;
        for(int i=0; i<4; i++)
        {
            if(canMove[i]==true && i!=opposite && i!= currentDirection)
            {
                moved=true;
                changedDirection=true;
                m[size++]=i;
            }
        }
        if(moved)
        {
            if(size==1)
            {
                moveGhost(ghosts[ghostNum],m[0]);
                moved=true;
                currentDirection=m[0];
            }
            else
            {
                size = rand()%2;
                moveGhost(ghosts[ghostNum],m[size]);
                moved=true;
                currentDirection=m[size];
            }
        }

        if(!moved)
        {
            if(canMove[currentDirection])
            {
                moveGhost(ghosts[ghostNum],currentDirection);
                moved=true;
            }
            else
            {
                moveGhost(ghosts[ghostNum],opposite);
                currentDirection=opposite;
                changedDirection=true;
                moved=true;
            }
        }
        sem_wait(&playerGhostSem);
        if(changedDirection)
            changeMoveDirectionGhost(ghosts[ghostNum],currentDirection);
        //Moving
        ghosts[ghostNum].sprite.setPosition(ghosts[ghostNum].ghostPos);
        if(ghosts[ghostNum].sprite.getGlobalBounds().intersects(player->sprite.getGlobalBounds()))
        {
            sf::Time time = playerSpawnClock.getElapsedTime();
            if(!powerUped)
            {
                if(time.asSeconds()>3)
                {
                player->playerPos.x=40;
                player->playerPos.y=40;
                player->sprite.setPosition(player->playerPos);
                playerSpawnClock.restart();
                lives--;
                }
            }
            else
            {
            score+=10;
            ghosts[ghostNum].ghostPos.x=ghosts[ghostNum].startPos.x;
            ghosts[ghostNum].ghostPos.y=ghosts[ghostNum].startPos.y;
            ghosts[ghostNum].sprite.setPosition(ghosts[ghostNum].ghostPos);
            keys[ghostNum].picked=false;
            keys[(ghostNum+1)%ghost_num].picked=false;
            acquired[ghostNum]=false;
            ghosts[ghostNum].roaming=false;
            if(!powerUped)
                ghosts[ghostNum].sprite.setTexture(*ghosts[ghostNum].textureDown);
            if(ghostNum%2==0)
            {
                intrest[ghostNum/2]=false;
            }
            sem_post(&ghostSem[ghostNum]);
            sem_post(&ghostSem[(ghostNum+1)%ghost_num]);
            }
        }
        sem_post(&playerGhostSem);
        //sleep(0.5);  
    }
    pthread_exit(NULL);
}

//Game Engine Thread
int main()
{
    XInitThreads(); //For SFML thread execution
    srand(time(0));
    sem_init(&playerGhostSem,0,1);
    sem_init(&pelletRespawnSem,0,1);
    sem_init(&gameStartSem,0,0);
    sem_init(&endGameSem,0,0);
    sem_init(&boostSem,0,1);
    for(int i=0;i<keys_num;i++)
    {
        sem_init(&ghostSem[i],0,1);
    }
    for(int i=0;i<runSemSize;i++)
    {
        sem_init(&runSem[i],0,1);
    }

    //Data
    Clock pelletsDrawClock;
    sf::Time time1;
    sf::Time pelletTempTime;
    sf::Time time1Temp;
    sf::Font font;
    Text Score;
    Text pauseText;
    Sprite liveSprite[lives];
    Texture texLive;
    coinsNum = calculateCoins();
    texLive.loadFromFile("pngs/pacman.png");

    for(int i=0;i<lives;i++)
    {
        liveSprite[i].setTexture(texLive);
        liveSprite[i].setPosition(950+(i*50),1210);
    }
    if(!font.loadFromFile("pngs/Arcade.ttf"))
    {
        cout<<"Font not found\n";
    }
    Score.setFont(font);
    Score.setString("Score : "+to_string(score));
    Score.setCharacterSize(30);
    Score.setFillColor(Color(250,250,250));
    Score.setPosition(40,1220);

    pauseText.setFont(font);
    pauseText.setString("Paused!");
    pauseText.setCharacterSize(30);
    pauseText.setFillColor(Color::Yellow);
    pauseText.setPosition(500,670);
    


    //Keys initialization
    Texture keyTexture;
    Texture permitTexture;
    keyTexture.loadFromFile("pngs/key.png");
    permitTexture.loadFromFile("pngs/permit.png");
    keys = new Key[keys_num];
    int ghostX = 590;
    int ghostY = 620;
    for(int i=0;i<keys_num;i++)
    {
        if(i==0)
        {
            keys[i].initialize(&keyTexture,ghostX-80,ghostY);
            keys[i].sprite.setScale(0.1,0.1);
        }
        else if(i==1)
        {
            keys[i].initialize(&permitTexture,ghostX+80,ghostY);
            keys[i].sprite.setScale(0.05,0.05);
        }
        else if(i==2)
        {
            keys[i].initialize(&keyTexture,ghostX+80,ghostY+160);
            keys[i].sprite.setScale(0.1,0.1);
        }
        else
        {
            keys[i].initialize(&permitTexture,ghostX-80,ghostY+160);
            keys[i].sprite.setScale(0.05,0.05);
        }
    }


    Pacman* player = new Pacman;

    //Ghost Initialization
    Texture* ghostRight;
    Texture* ghostLeft;
    Texture* ghostUp;
    Texture* ghostDown;
    Texture* ghostFrightened;
    ghostFrightened = new Texture;
    
    ghostFrightened->loadFromFile("pngs/ghostFrighten.png");
    Ghost* ghosts = new Ghost[ghost_num];
    for(int i=0;i <ghost_num;i++)
    {
        ghostRight = new Texture;
        ghostLeft = new Texture;
        ghostUp = new Texture;
        ghostDown = new Texture;
        if(i==0)
        {
            ghostRight->loadFromFile("pngs/redGhostRight.png");
            ghostLeft->loadFromFile("pngs/redGhostLeft.png");
            ghostUp->loadFromFile("pngs/redGhostUp.png");
            ghostDown->loadFromFile("pngs/redGhostDown.png");
            ghosts[i].initialize(ghostRight,ghostLeft,ghostUp,ghostDown,ghostFrightened,ghostX,ghostY);
        }
        else if(i==1)
        {
            ghostRight->loadFromFile("pngs/blueGhostRight.png");
            ghostLeft->loadFromFile("pngs/blueGhostLeft.png");
            ghostUp->loadFromFile("pngs/blueGhostUp.png");
            ghostDown->loadFromFile("pngs/blueGhostDown.png");
            ghosts[i].initialize(ghostRight,ghostLeft,ghostUp,ghostDown,ghostFrightened,ghostX + 80,ghostY+80);
        }
        else if(i==2)
        {
            ghostRight->loadFromFile("pngs/pinkGhostRight.png");
            ghostLeft->loadFromFile("pngs/pinkGhostLeft.png");
            ghostUp->loadFromFile("pngs/pinkGhostUp.png");
            ghostDown->loadFromFile("pngs/pinkGhostDown.png");
            ghosts[i].initialize(ghostRight,ghostLeft,ghostUp,ghostDown,ghostFrightened,ghostX,ghostY+160);
        }
        else
        {
            ghostRight->loadFromFile("pngs/orangeGhostRight.png");
            ghostLeft->loadFromFile("pngs/orangeGhostLeft.png");
            ghostUp->loadFromFile("pngs/orangeGhostUp.png");
            ghostDown->loadFromFile("pngs/orangeGhostDown.png");
            ghosts[i].initialize(ghostRight,ghostLeft,ghostUp,ghostDown,ghostFrightened,ghostX - 80,ghostY + 80);
        }
            
        acquired[i]=false;
    }
    powerPellets = new PowerPellet[power_pellets_num];

    RenderWindow* window = new RenderWindow(VideoMode(1200,1300),"Pacman");
    //window->(Vector2u(1000,1100));
    player->sprite.setPosition(40,40);
    //player.sprite.setScale(0.115f, 0.115f);

    Argument arg(window,player,ghosts);
    if(pthread_create(&uitid, NULL,uiThreadFun,(void*)&arg) != 0)
    {
        cout<<"Player Thread not created"<<endl;
        return 0;
    }

    sem_wait(&gameStartSem);
    if(!window->isOpen())
    {
        return 0;
    }
    Argument arg2(window,player,ghosts,0);
    if(pthread_create(&gtid0, NULL, ghostThreadFun, (void*)&arg2) != 0)
    {
        cout<<"Ghost Thread not created"<<endl;
        return 0;
    }
    Argument arg3(window,player,ghosts,1);
    if(pthread_create(&gtid1, NULL, ghostThreadFun, (void*)&arg3) != 0)
    {
        cout<<"Ghost Thread not created"<<endl;
        return 0;
    }
    Argument arg4(window,player,ghosts,2);
    if(pthread_create(&gtid2, NULL, ghostThreadFun, (void*)&arg4) != 0)
    {
        cout<<"Ghost Thread not created"<<endl;
        return 0;
    }
    Argument arg5(window,player,ghosts,3);
    if(pthread_create(&gtid3, NULL, ghostThreadFun, (void*)&arg5) != 0)
    {
        cout<<"Ghost Thread not created"<<endl;
        return 0;
    }

    while(gameRunning)
    {
        Event e;
        while(window->pollEvent(e))
        {
            if(e.type == Event::Closed)
            {
                gameRunning=false;
                window->close();
            }
            if(e.type == sf::Event::KeyReleased)
            {
            if(e.key.code == Keyboard::Escape)
            {
                Event b;
                paused=true;
                pelletTempTime = pelletsDrawClock.getElapsedTime();
                time1Temp = powerupClock.getElapsedTime();
                window->draw(pauseText);
                window->display();
                while(paused)
                {
                    while(window->pollEvent(b))
                    {
                    if(b.type == Event::Closed)
                    {
                        window->close();
                        paused=false;
                    }
                    if(b.type == sf::Event::KeyReleased && b.key.code == Keyboard::Escape)
                    {
                        paused=false;
                    }
                    }
                }
                pelletTempTime = pelletsDrawClock.getElapsedTime()-pelletTempTime;
                time1Temp = powerupClock.getElapsedTime() - time1Temp;
            }
            }
        }
        //Ending powerup time of player
        time1 = powerupClock.getElapsedTime()-time1Temp;
        if(time1.asSeconds()>=5 && powerUped)
        {
            powerUped=false;
            for(int i=0;i<ghost_num;i++)
            {
                ghosts[i].normalizeGhost();
            }
            powerupClock.restart();
            time1Temp = powerupClock.getElapsedTime();
        }

        //Respawning Pellets
        sem_wait(&pelletRespawnSem);
        if(power_pellets_eaten==power_pellets_num && !powerUped)
        {
            for(int i=0;i<power_pellets_num;i++)
            {
                powerPellets[i].respawn();
                power_pellets_eaten=0;
            }
        }
        sem_post(&pelletRespawnSem);

        //Revoking boost from ghost
        sem_wait(&boostSem);
        sf::Time time=boostTime.getElapsedTime();
        if(numBoosts==0 && time.asSeconds()>3)
        {
            ghosts[boostGhostNum].ghostSpeed-=0.1;
            ghosts[boostGhostNum].ghostPos.x = round(ghosts[boostGhostNum].ghostPos.x);
            ghosts[boostGhostNum].ghostPos.y = round(ghosts[boostGhostNum].ghostPos.y);
            ghosts[boostGhostNum].sprite.setPosition(ghosts[boostGhostNum].ghostPos);
            numBoosts++;
        }
        sem_post(&boostSem);
        window->clear(Color::Black);
        //pthread_mutex_lock(&mutex);
        //Draw the maze
        for (int i = 0; i < board_height; ++i) 
        {
            for (int j = 0; j < board_width; ++j) 
            {
                if (maze[i][j] == 1) 
                {
                    sf::RectangleShape wall(sf::Vector2f(40, 40));
                    wall.setPosition(j * 40, i * 40);
                    wall.setFillColor(sf::Color::Blue);
                    window->draw(wall);
                }
                else if(maze[i][j] == 0)
                {
                    CircleShape coin(5);
                    coin.setPosition(j*40 + 15, i*40 + 15);
                    coin.setFillColor(Color(234,182,118));
                    window->draw(coin);
                }
            }
        }

        //Pellets
        time1 = pelletsDrawClock.getElapsedTime()-pelletTempTime;
        if(time1.asMilliseconds()<200)
        {
        for(int i=0;i<power_pellets_num;i++)
        {
            if(!powerPellets[i].eaten && !powerUped)
            {
                window->draw(powerPellets[i].pellet);
            }
        }
        }
        else if(time1.asMilliseconds()>300)
        {
            pelletsDrawClock.restart();
            pelletTempTime=pelletsDrawClock.getElapsedTime();
        }

        window->draw(player->sprite);
        for(int i=0; i<ghost_num;i++)
        {
            window->draw(ghosts[i].sprite);
        }
        for(int i=0; i<keys_num;i++)
        {
            if(!keys[i].picked)
                window->draw(keys[i].sprite);
        }
        Score.setString("Score : "+to_string(score));
        window->draw(Score);
        for(int i=0;i<lives;i++)
        {
            window->draw(liveSprite[i]);
        }
        window->display();
        if(coinsNum==0 || lives==0)
        {
            gameRunning=false;
        }
    }
    sem_wait(&endGameSem);
    return 0;
}
