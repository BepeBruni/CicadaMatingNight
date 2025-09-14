// https://pubs.opengroup.org/onlinepubs/7908799/xcurses/curses.h.html

#include <curses.h>
#include <stdlib.h>
#include <time.h>

// 8 colors for standard Curses
#define PALLETE_SIZE (COLOR_WHITE - COLOR_BLACK + 1)
#define COLOR_WHITEST 8
#define COLOR_CICADA 9
#define COLOR_PINK 10
#define COLOR_PURPLE 11
#define COLOR_REDER 12
#define COLOR_GRAY 13

typedef enum  state{
  MENU = 0,
  INGAME,
  CREDITS,
  CONFIG,
  CUSTOM
}state;

typedef struct map
{
    char *chord;
    int size;
    int diff;
    int bpm;
    int density;
    int counter;

}map;

// Estrutura com estado interno da aplica��o
typedef struct gameData
{
    int ultimaTecla;

    map maps[10];

    int score;
    int miss;
    int pose;
    int poseTime;
    int sliderTimer;
    int end;

    int scene;
    int move;
    int excitness;

    state status;

    int unlocked;

    int menuPointer;
    int configPointer;
    char customPointer;

    char tecla[5];
    int keyLogger;



} gameData;

//////////////////////////////////////////////////////////////////////
// Fun��es auxiliares para a biblioteca Curses
//////////////////////////////////////////////////////////////////////
void initScreen()
{
#ifdef XCURSES
    Xinitscr(argc, argv);
#else
    initscr();
#endif

    if (has_colors())
    {
        int bg = 0, fg = 0;

        start_color();

        for(bg = COLOR_BLACK; bg <= COLOR_WHITE; bg++)
            for(fg = COLOR_BLACK; fg <= COLOR_WHITE; fg++)
                init_pair(bg*PALLETE_SIZE + fg + 1, fg, bg); // color 0 is system default (reserved)
    }

    // Trata a tecla Enter como \n
    //nl();
    // Teclas digitadas pelo usu�rio n�o aparecem na tela
    noecho();
    // 0 para cursor invis�vel
    curs_set(0);
    // Define getch como non-blocking de acordo com o timeout abaixo
    nodelay(stdscr, TRUE);
    // Timeout em 0 determina getch como non-blocking, n�o espera entrada do usu�rio
    timeout(0);
    // Habilita teclas de function (F1, F2, ...), flechas, etc
    keypad(stdscr, TRUE);
}

void setColor(short int fg, short int bg, chtype attr)
{
    chtype color = COLOR_PAIR(bg*PALLETE_SIZE + fg + 1);
    color |= attr;
    attrset(color);
}

void mapMaker(gameData * game,int index, int dificuldade, int tamanho, int densidade,  int velocidade){


    game->maps[index].diff = dificuldade;
    game->maps[index].size = tamanho;
    game->maps[index].density = densidade;
    game->maps[index].counter = 0;
    game->maps[index].bpm = velocidade;
    for (int i = 0; i < tamanho; i++) {

            if(i< 100 || i> (tamanho -80)){
                game->maps[index].chord[i] = '-';
            }else{
                if((rand()%1000) > densidade){
                game->maps[index].chord[i] = 'O';
                game->maps[index].counter++;
                }else{
                game->maps[index].chord[i] = '-';
                    }
            }
        }

    for(int i = (tamanho - (dificuldade+1) ); i > (tamanho - ((dificuldade*2)+1)); i--){
        game->maps[index].chord[i] = '#';
    }

    game->maps[index].counter*=10;
    game->maps[index].counter= game->maps[index].counter/10*7;

}





//////////////////////////////////////////////////////////////////////
// Fun��es da aplica��o
//////////////////////////////////////////////////////////////////////
void initGame(gameData * game)
{


    game->excitness = 1;

    game->scene = 0;

    game->status = MENU;

    game->keyLogger =-1;

    game->menuPointer = 14;

    game->configPointer = 21;

    game->customPointer = 9;


    game->maps[7].chord = malloc(20000*sizeof(char));
    game->maps[6].chord = malloc(20000*sizeof(char));
    game->maps[5].chord = malloc(20000*sizeof(char));
    game->maps[4].chord = malloc(20000*sizeof(char));
    game->maps[3].chord = malloc(20000*sizeof(char));
    game->maps[2].chord = malloc(20000*sizeof(char));
    game->maps[1].chord = malloc(20000*sizeof(char));


    game->unlocked = 0;

    game->ultimaTecla = -1;

    mapMaker(&game, 2, 4, 1200, 850, 8);
    mapMaker(&game, 3, 4, 1400, 750, 7);
    mapMaker(&game, 4, 4, 1500, 700, 6);
    mapMaker(&game, 5, 5, 1600, 850, 8);
    mapMaker(&game, 6, 5, 1600, 800, 7);
    mapMaker(&game, 7, 5, 1700, 750, 6);
    mapMaker(&game, 8, 4, 1200, 850, 8);

    game->score = 0;
    game->miss = 0;

    game->pose = 0;
    game->poseTime = 0;

    game->sliderTimer = 0;
    game->end = 0;
    game->move = 63;

    game->tecla[0] = 'a';
    game->tecla[1] = 's';
    game->tecla[2] = 'd';
    game->tecla[3] = 'j';
    game->tecla[4] = 'k';

    FILE *pConfig = fopen("../gamedata/config/config.txt", "r");

    if(pConfig != NULL){



    char config[6][100];

    fgets(config[0], 100, pConfig);
    fgets(config[1], 100, pConfig);
    fgets(config[2], 100, pConfig);
    fgets(config[3], 100, pConfig);
    fgets(config[4], 100, pConfig);
    fgets(config[5], 100, pConfig);


    fclose(pConfig);

    game->tecla[0] = atoi(config[0]);
    game->tecla[1] = atoi(config[1]);
    game->tecla[2] = atoi(config[2]);
    game->tecla[3] = atoi(config[3]);
    game->tecla[4] = atoi(config[4]);
    game->unlocked = atoi(config[5]);

    }else{
        fclose(pConfig);
        FILE *pConfig = fopen("../gamedata/config/config.txt", "w");

        fprintf(pConfig,"%d\n%d\n%d\n%d\n%d\n%d\n", game->tecla[0], game->tecla[1], game->tecla[2], game->tecla[3], game->tecla[4], game->unlocked);

        fclose(pConfig);
    }
}

// Gerencia entradas do usu�rio e controla o estado interno em game
// H� diversas op��es de teclas na Curses, como KEY_UP, KEY_DOWN, etc.
void handleInputs(gameData * game,int keys[])
{
    int entrada = keys[0];

    if(entrada != -1)
        game->ultimaTecla = entrada;

    int key0=0;
    int key1=0;
    int key2=0;
    int key3=0;
    int key4=0;

    switch(game->status){
    case MENU:
        switch(game->ultimaTecla){
        case KEY_UP:
            Beep(1000, 50);
            game->menuPointer = game->menuPointer - 3;
            break;

        case KEY_DOWN:
            Beep(1000, 50);
            game->menuPointer = game->menuPointer + 3;
            break;

        case 10:
            Beep(1000, 50);
            Beep(1500, 20);
            if(game->menuPointer == 14){
                game->status = INGAME;
                game->scene = 1;
            }
            if(game->menuPointer == 17 && game->unlocked == 1){
                game->status = CUSTOM;
            }
            if(game->menuPointer == 20){
                game->status = CONFIG;
            }
            if(game->menuPointer == 23){
                curs_set(1);
                endwin();
                exit(EXIT_SUCCESS);
            }
        }
    break;
    case INGAME:


        break;
    case  CREDITS:

            if(game->ultimaTecla != -1){
                Beep(1000, 50);
                Beep(1500, 20);
                Beep(200, 10);
                Sleep(2000);
                game->status = MENU;
            }

        break;
    case CONFIG:

        switch(game->ultimaTecla){
        case KEY_LEFT:
            Beep(1000, 50);
            game->configPointer = game->configPointer - 18;
            break;

        case KEY_RIGHT:
            Beep(1000, 50);
            game->configPointer = game->configPointer + 18;
            break;

        case 10:
            Beep(1000, 50);
            Beep(1500, 20);
            if(game->configPointer == 21){
                game->keyLogger =0;
            }
            if(game->configPointer == 39){
                game->keyLogger =1;
            }
            if(game->configPointer == 57){
                game->keyLogger =2;
            }
            if(game->configPointer == 75){
                game->keyLogger =3;
            }
            if(game->configPointer == 93){
                game->keyLogger =4;
            }
            if(game->configPointer == 111){
            FILE *pConfig = fopen("../gamedata/config/config.txt", "w");

            fprintf(pConfig,"%d\n%d\n%d\n%d\n%d\n%d\n", game->tecla[0], game->tecla[1], game->tecla[2], game->tecla[3], game->tecla[4], game->unlocked);

            fclose(pConfig);
                game->status = MENU;

            }

        }
        if(game->keyLogger != -1){
                if(game->ultimaTecla != -1&&game->ultimaTecla != 10){
                    Beep(2000, 50);
                    Beep(2500, 20);
                    game->tecla[game->keyLogger] = game->ultimaTecla;
                    game->keyLogger = -1;
                }
        }
        break;
        case CUSTOM:
            switch(game->ultimaTecla){
            case KEY_UP:
            Beep(1000, 50);
            game->customPointer = game->customPointer - 3;
            break;

            case KEY_DOWN:
            Beep(1000, 50);
            game->customPointer = game->customPointer + 3;
            break;
            case 10:
                Beep(1000, 50);
                Beep(1500, 20);
                if(game->customPointer == 21){
                    mapMaker(&game, 8, game->maps[7].diff, game->maps[7].size, game->maps[7].density, game->maps[7].bpm);
                    game->scene = 7;
                    game->status = INGAME;
                }
                if(game->customPointer == 24){
                    game->status = MENU;
                }
        }
        if(game->customPointer == 9){
            switch(game->ultimaTecla){
            case KEY_LEFT:
                Beep(500, 50);
                game->maps[7].size -= 100;
                break;
            case KEY_RIGHT:
                Beep(500, 50);
                game->maps[7].size += 100;
                break;

            }
        }
        if(game->customPointer == 12){
            switch(game->ultimaTecla){
            case KEY_LEFT:
                Beep(500, 50);
                game->maps[7].diff -= 1;
                break;
            case KEY_RIGHT:
                Beep(500, 50);
                game->maps[7].diff += 1;
                break;

            }
        }
        if(game->customPointer == 15){
            switch(game->ultimaTecla){
            case KEY_LEFT:
                Beep(500, 50);
                game->maps[7].bpm -= 1;
                break;
            case KEY_RIGHT:
                Beep(500, 50);
                game->maps[7].bpm += 1;
                break;

            }
        }
        if(game->customPointer == 18){
            switch(game->ultimaTecla){
            case KEY_LEFT:
                Beep(500, 50);
                game->maps[7].density -= 10;
                break;
            case KEY_RIGHT:
                Beep(500, 50);
                game->maps[7].density += 10;
                break;
            }
        }

        break;
}




    //reconhecimento de tecla
    for(int i = 0; i<5;i++){
            if(keys[i]==game->tecla[0]){
                key0 = 1;
            }
            if(keys[i]==game->tecla[1]){
                key1 = 1;
            }
            if(keys[i]==game->tecla[2]){
                key2 = 1;
            }
            if(keys[i]==game->tecla[3]){
                key3 = 1;
            }
            if(keys[i]==game->tecla[4]){
                key4 = 1;
            }
    }

    //acertos

    if(game->maps[game->scene].chord[game->maps[game->scene].diff+3]=='O'){
            if(key1==1){
                Beep(3261,20);
                game->score += 10;
                game->maps[game->scene].chord[game->maps[game->scene].diff+3]= '*';
                game->pose = 1;
                game->poseTime = 0;
            }
    }
    if(game->maps[game->scene].chord[game->maps[game->scene].diff+2]=='O'){
            if(key2==1){
                Beep(3330,20);
                game->score += 10;
                game->maps[game->scene].chord[game->maps[game->scene].diff+2]= '*';
                game->pose = 2;
                game->poseTime = 0;
            }
    }
    if(game->maps[game->scene].chord[game->maps[game->scene].diff+1]=='O'){
            if(key3==1){
                Beep(3392,20);
                game->score += 10;
                game->maps[game->scene].chord[game->maps[game->scene].diff+1]= '*';
                game->pose = 3;
                game->poseTime = 0;
            }
    }


    if(game->maps[game->scene].chord[game->maps[game->scene].diff]=='O'){
            if(key4==1){
                Beep(3494,20);
                game->score += 10;
                game->maps[game->scene].chord[game->maps[game->scene].diff]= '*';
                game->pose = 4;
                game->poseTime = 0;
            }
        }

    if(game->maps[game->scene].diff == 5 ){

        if(game->maps[game->scene].chord[game->maps[game->scene].diff+4]=='O'){
            if(key0==1){
                Beep(3218,20);
                game->score += 10;
                game->maps[game->scene].chord[game->maps[game->scene].diff+4]= '*';
                game->pose = 6;
                game->poseTime = 0;
            }
        }
        if(game->maps[game->scene].chord[game->maps[game->scene].diff+4]=='-'){
        if(key0==1){
                Beep(100,15);
                game->score -= 7;
                game->miss++;
                game->pose = 5;
                game->poseTime = 0;
            }
    }

    }


    //erros

    if(game->maps[game->scene].chord[game->maps[game->scene].diff+3]=='-'){
        if(key1==1){
                Beep(100,15);
                game->score -= 7;
                game->miss++;
                game->pose = 5;
                game->poseTime = 0;
            }
    }
    if(game->maps[game->scene].chord[game->maps[game->scene].diff+2]=='-'){
        if(key2==1){
                Beep(100,15);
                game->score -= 7;
                game->miss++;
                game->pose = 5;
                game->poseTime = 0;
            }
    }
    if(game->maps[game->scene].chord[game->maps[game->scene].diff+1]=='-'){
        if(key3==1){
                Beep(100,15);
                game->score -= 7;
                game->miss++;
                game->pose = 5;
                game->poseTime = 0;
            }
    }
    if(game->maps[game->scene].chord[game->maps[game->scene].diff]=='-'){
        if(key4==1){
                Beep(100,15);
                game->score -= 7;
                game->miss++;
                game->pose = 5;
                game->poseTime = 0;
            }
    }

    //comandos gerais
    switch(game->ultimaTecla)
    {

        case '.':
            game->excitness = 4;
            game->end = 1;
            break;
        case KEY_RESIZE:
            // Finaliza a tela atual e cria uma nova
            endwin();
            initScreen();

            clear();
            refresh();

            break;
    }
}

void doUpdate(gameData * game, int keys[])
{
    game->ultimaTecla = -1;
    for(int i = 0; i<5;i++){
        keys[i] = -1;
    }

    switch(game->status){
    case MENU:

        if(game->menuPointer >23){
            game->menuPointer = 23;
        }
        if(game->menuPointer <14){
            game->menuPointer = 14;
        }
        break;
    case INGAME:

        game->sliderTimer++;

        if(game->maps[game->scene].chord[game->maps[game->scene].diff+1]=='#'){
                Beep(4000,10);
                game->pose = 0;
                game->poseTime = 0;
                game->end= 1;
            }


        if(game->sliderTimer > game->maps[game->scene].bpm && game->end == 0){
            for(int i = 0; i < game->maps[game->scene].size-game->maps[game->scene].diff; i++)
                {
                    game->maps[game->scene].chord[i] =game->maps[game->scene].chord[i+game->maps[game->scene].diff];
                    game->sliderTimer=0;

                }
        }


        game->poseTime++;
        if(game->poseTime>game->maps[game->scene].bpm * 2){
            game->pose = 0;
        }
        if(game->end == 1 && game->excitness != 4){
            Beep(10000,10000);
            if(game->scene == 7){
            game->excitness = 1;
            game->score = 0;
            game->miss = 0;

            game->pose = 0;
            game->poseTime = 0;

            game->sliderTimer = 0;
            game->end = 0;
            game->move = 63;

            game->status = CUSTOM;
            game->scene = 0;

            }else{
            curs_set(1);
            endwin();
            exit(EXIT_SUCCESS);
            }

        }
        if(game->move <= 0){
            Sleep(3000);

            game->excitness = 1;
            game->score = 0;
            game->miss = 0;

            game->pose = 0;
            game->poseTime = 0;

            game->sliderTimer = 0;
            game->end = 0;
            game->move = 63;

            if(game->scene == 7){
                game->status = CUSTOM;
                game->scene = 0;
            }

            else if(game->scene == 6){
                game->status = CREDITS;
                game->scene = 0;
                Beep(261, 300);//C
                Beep(293, 300);//D
                Beep(329, 300);//E
                Beep(261, 300);//C
                Beep(349, 900);//F
                Sleep(180);

                Beep(329, 300);
                Beep(349, 300);//F
                Beep(329, 300);
                Beep(293, 900);

                Sleep(110);


                Beep(329, 500);//E
                Beep(261, 500);//C
                Beep(293, 500);//D

                Sleep(100);
                Beep(329, 700);//E
                Beep(329, 500);//E
                Beep(329, 500);//E
                Beep(293, 500);//D
                Beep(261, 800);//C

                game->unlocked =1;

                FILE *pConfig = fopen("../gamedata/config/config.txt", "w");
                fprintf(pConfig,"%d\n%d\n%d\n%d\n%d\n%d\n", game->tecla[0], game->tecla[1], game->tecla[2], game->tecla[3], game->tecla[4], game->unlocked);
                fclose(pConfig);

                mapMaker(&game, 2, 4, 1200, 850, 8);
                mapMaker(&game, 3, 4, 1400, 750, 7);
                mapMaker(&game, 4, 4, 1500, 700, 6);
                mapMaker(&game, 5, 5, 1600, 850, 8);
                mapMaker(&game, 6, 5, 1600, 800, 7);
                mapMaker(&game, 7, 5, 1700, 750, 6);

            }else{
                game->scene++;
                }

        }

        break;
    case  CREDITS:


        break;

    case CONFIG:

        if(game->configPointer >111){
            game->configPointer = 111;
        }
        if(game->configPointer <21){
            game->configPointer = 21;
        }

        break;
    case CUSTOM:

        if(game->customPointer >24){
            game->customPointer = 24;
        }
        if(game->customPointer <9){
            game->customPointer = 9;
        }

        if(game->maps[7].size >19500){
            game->maps[7].size = 19500;
        }
        if(game->maps[7].size <500){
            game->maps[7].size = 500;
        }

        if(game->maps[7].diff >5){
            game->maps[7].diff = 5;
        }
        if(game->maps[7].diff <4){
            game->maps[7].diff = 4;
        }

        if(game->maps[7].bpm >20){
            game->maps[7].bpm = 20;
        }
        if(game->maps[7].bpm <1){
            game->maps[7].bpm = 1;
        }

        if(game->maps[7].density >950){
            game->maps[7].density = 950;
        }
        if(game->maps[7].density <50){
            game->maps[7].density = 50;
        }

        break;

    }



}

void drawScreen(gameData * game, int keys[])
{
    int fg = 0, bg = 0;
    int k = 0;
    int l= 1;

    //arquivos
    FILE *pPlayer = fopen("../gamedata/sprites/player/sprites.txt", "r");

    char player[8][300];

    fgets(player[0], 300, pPlayer);
    fgets(player[1], 300, pPlayer);
    fgets(player[2], 300, pPlayer);
    fgets(player[3], 300, pPlayer);
    fgets(player[4], 300, pPlayer);
    fgets(player[5], 300, pPlayer);
    fgets(player[6], 300, pPlayer);
    fgets(player[7], 300, pPlayer);

    fclose(pPlayer);


    FILE *pHeaders = fopen("../gamedata/sprites/text/headers.txt", "r");

    char headers[8][600];

    fgets(headers[0], 300, pHeaders);
    fgets(headers[1], 600, pHeaders);
    fgets(headers[2], 300, pHeaders);
    fgets(headers[3], 300, pHeaders);

    fclose(pHeaders);


    FILE *pNumbers = fopen("../gamedata/sprites/text/numbers.txt", "r");

    char numbers[8][300];

    fgets(numbers[0], 300, pNumbers);
    fgets(numbers[1], 300, pNumbers);
    fgets(numbers[2], 300, pNumbers);
    fgets(numbers[3], 300, pNumbers);
    fgets(numbers[4], 300, pNumbers);
    fgets(numbers[5], 300, pNumbers);
    fgets(numbers[6], 300, pNumbers);

    fclose(pNumbers);


    FILE *pCredits = fopen("../gamedata/sprites/text/credits.txt", "r");

    char credits[2][600];

    fgets(credits[0], 600, pCredits);
    fgets(credits[1], 600, pCredits);


    fclose(pCredits);


    clear();

    //cores
    start_color();

    init_color(COLOR_WHITEST, 1000, 1000, 1000);
    init_color(COLOR_CICADA, 10, 670, 320);
    init_color(COLOR_PINK, 1000, 405, 615);
    init_color(COLOR_PURPLE, 800, 000, 1000);
    init_color(COLOR_REDER, 1000, 000, 000);
    init_color(COLOR_GRAY, 200, 200, 200);


    init_pair(1,COLOR_REDER, COLOR_BLACK);
    init_pair(2,COLOR_YELLOW, COLOR_BLACK);
    init_pair(3,COLOR_PURPLE, COLOR_BLACK);
    init_pair(4,COLOR_CYAN, COLOR_BLACK);
    init_pair(5,COLOR_BLUE, COLOR_BLACK);
    init_pair(6,COLOR_MAGENTA, COLOR_BLACK);
    init_pair(7,COLOR_CICADA, COLOR_BLACK);
    init_pair(8,COLOR_PINK, COLOR_BLACK);
    init_pair(19,COLOR_GRAY, COLOR_BLACK);
    init_pair(20,COLOR_BLACK, COLOR_CYAN);
    init_pair(21,COLOR_BLACK, COLOR_BLUE);

    bkgd(COLOR_PAIR(7));



    switch(game->status){

    case MENU:

        int pixelLogo =0;

        for(int i = 5; i <11; i++){

            for(int j = 24; j <94; j++){
                mvaddch(i,j,headers[1][pixelLogo]);
                pixelLogo++;
            }
        }
        mvaddch(14,53,' ');
        printw("Play");
        mvaddch(17,53,' ');
        printw("Custom");
        mvaddch(20,53,' ');
        printw("Controls");
        mvaddch(23,53,' ');
        printw("Quit");
        mvaddch(28,2,' ');
        printw("*Enter, arrow keys");


        mvaddch(game->menuPointer,52, '>');

        for(int i = 14; i < 24; i++){
            for(int j = 52; j< 65; j++){
                mvchgat(i,j, 1,0,0,NULL);
            }
        }
        if(game->unlocked == 0){
                for(int j = 53; j< 65; j++){
                mvchgat(17,j, 1,0,19,NULL);
                }

        }

        for(int j = 53; j< 65; j++){
                mvchgat(game->menuPointer,j, 1,A_STANDOUT,0,NULL);
            }

        if(game->menuPointer == 17&& game->unlocked == 0){
            for(int j = 53; j< 65; j++){
                mvchgat(game->menuPointer,j, 1,A_STANDOUT,19,NULL);
            }
        }



        break;
    case INGAME:

        //map
        for(int i = 24; i > 4; i--){

        for(int j= 55 + game->maps[game->scene].diff; j >55; j--){
            mvaddch(i, j, game->maps[game->scene].chord[k]);
            if(k > game->maps[game->scene].diff-1 && k < game->maps[game->scene].diff*2){
                mvchgat(i,j, 1,A_STANDOUT,l,NULL);
            }else{
                mvchgat(i,j, 1,0,l,NULL);
            }

            l++;
            if(l > game->maps[game->scene].diff){
                l=1;
            }

            k = k + 1;
            }
        }

        if(game->maps[game->scene].diff == 5){
            mvchgat(23,56, 1,0,21,NULL);
            mvchgat(23,57, 1,0,20,NULL);
        }else{
            mvchgat(23,56, 1,0,20,NULL);
        }

        mvaddch(26, 2, ' ');

        printw("Score: %d", game->score);
        printw("\n   Miss: %d", game->miss);

        //progresao

        mvaddch(27,55,'[');
        mvaddch(27,56,'=');
        mvaddch(27,57,'=');
        mvaddch(27,58,'=');
        mvaddch(27,59,'S');
        mvaddch(27,60,'2');

        mvchgat(27,55, 1,0,0,NULL);
        mvchgat(27,56, 1,0,0,NULL);
        mvchgat(27,57, 1,0,0,NULL);
        mvchgat(27,58, 1,0,0,NULL);
        mvchgat(27,59, 1,0,0,NULL);
        mvchgat(27,60, 1,0,0,NULL);



        if(game->score > game->maps[game->scene].counter/6){
            mvchgat(27,55, 1,0,8,NULL);
            if(game->score > game->maps[game->scene].counter/3){
                mvchgat(27,56, 1,0,8,NULL);
                game->excitness = 2;
                if(game->score > game->maps[game->scene].counter/2){
                mvchgat(27,57, 1,0,8,NULL);
                    if(game->score > game->maps[game->scene].counter/6*4){
                        mvchgat(27,58, 1,0,8,NULL);
                        game->excitness = 3;
                        if(game->score > game->maps[game->scene].counter/6*5){
                        mvchgat(27,59, 1,0,8,NULL);
                            if(game->score > game->maps[game->scene].counter){
                                mvchgat(27,60, 1,0,8,NULL);
                                game->excitness = 4;
                                }
                            }
                        }
                }
            }
        }
        //ending
        if(game->end == 1){
            if(game->excitness == 4){

                int p=0;
                for(int i = 12; i <21; i++){

                    for(int j = 63 + game->move; j < 93 + game->move; j++){
                    mvaddch(i,j,player[7][p]);
                    if(p == 96||p == 97||p == 156||p == 157){
                            mvchgat(i,j, 1,1,8,NULL);
                        }
                    p++;
                    }
                }game->move--;
            }
        }
            //moldura diff normal
        for(int i=5; i<25; i++){
            mvaddch(i,55,ACS_VLINE);
        }
        for(int i=5; i<25; i++){
            mvaddch(i,56 + game->maps[game->scene].diff,ACS_VLINE);
        }

        for(int i=1; i<119; i++){
        mvaddch(4,i,ACS_HLINE);
        }
        for(int i=1; i<119; i++){
        mvaddch(25,i,ACS_HLINE);
        }

        mvaddch(4,56 + game->maps[game->scene].diff,ACS_TTEE);
        mvaddch(4,55,ACS_TTEE);

        mvaddch(25,56 + game->maps[game->scene].diff,ACS_BTEE);
        mvaddch(25,55,ACS_BTEE);

        mvaddch(23,55,ACS_LTEE);
        mvaddch(23,56 + game->maps[game->scene].diff,ACS_RTEE);


        //sprites
        int rany = rand()%game->excitness - game->excitness;
        int ranx = rand()%game->excitness - game->excitness;

        int pixelPlayer =0;

        for(int i = 13+rany; i <22+rany; i++){

            for(int j = 13+ranx; j <43+ranx; j++){
                mvaddch(i,j,player[game->pose][pixelPlayer]);
                pixelPlayer++;
            }
        }

        int pixelNight =0;

        for(int i = 1; i <4; i++){

            for(int j = 1; j <22; j++){
                mvaddch(i,j,headers[0][pixelNight]);
                pixelNight++;
            }
        }

        int pixelNumber =0;

        for(int i = 1; i <4; i++){

            for(int j = 22; j <27; j++){
                mvaddch(i,j,numbers[game->scene][pixelNumber]);
                pixelNumber++;
            }
        }

        if(game->scene == 7){

            int pixelCustom =0;

        for(int i = 1; i <4; i++){

            for(int j = 1; j <27; j++){
                mvaddch(i,j,headers[3][pixelCustom]);
                pixelCustom++;
            }
        }
        }


        break;
    case CREDITS:



        int pixelFurry=0;
            for(int i = 14; i <29; i++){

            for(int j = 91; j <119; j++){
                mvaddch(i,j,credits[1][pixelFurry]);
                pixelFurry++;
                }
            }
        int pixelThx=0;
            for(int i = 12; i <  18; i++){

            for(int j = 10; j <87; j++){
                mvaddch(i,j,credits[0][pixelThx]);
                pixelThx++;
                }
            }



        break;

    case CONFIG:

            int pixelConfig=0;
            for(int i = 5; i <8; i++){

            for(int j = 42; j <74; j++){
                mvaddch(i,j,headers[2][pixelConfig]);
                pixelConfig++;
                }
            }
            mvaddch(13,18,' ');
            printw("Key 1             Key 2             Key 3             Key 4             Key 5");
            mvaddch(14,21,game->tecla[0]);
            mvaddch(14,39,game->tecla[1]);
            mvaddch(14,57,game->tecla[2]);
            mvaddch(14,75,game->tecla[3]);
            mvaddch(14,93,game->tecla[4]);
            mvaddch(14,111,'X');
            mvaddch(15,game->configPointer,'^');

            mvaddch(28,2,' ');
            printw("*Enter + new key, arrow keys");

            for(int j = 2; j< 110; j++){
                mvchgat(13,j, 1,0,5,NULL);
            }
            for(int j = 35; j< 110; j++){
                mvchgat(13,j, 1,0,4,NULL);
            }
            for(int j = 53; j< 110; j++){
                mvchgat(13,j, 1,0,3,NULL);
            }
            for(int j = 70; j< 110; j++){
                mvchgat(13,j, 1,0,2,NULL);
            }
            for(int j = 88; j< 110; j++){
                mvchgat(13,j, 1,0,1,NULL);
            }
            for(int j = 2; j< 112; j++){
                mvchgat(14,j, 1,0,0,NULL);
            }
            for(int j = 2; j< 112; j++){
                mvchgat(15,j, 1,0,0,NULL);
            }

        break;
        case CUSTOM:

            int pixelCustom=0;
            for(int i = 3; i <  6; i++){

            for(int j = 46; j <72; j++){
                mvaddch(i,j,headers[3][pixelCustom]);
                pixelCustom++;
                }
            }
            mvaddch(9, 49,' ');
            printw("Size:   %d", game->maps[7].size);
            mvaddch(12, 49,' ');
            printw("Notes:   %d",game->maps[7].diff);
            mvaddch(15, 49,' ');
            printw("Speed:   %d",game->maps[7].bpm);
            mvaddch(18, 49,' ');
            printw("Density:   %d", game->maps[7].density);
            mvaddch(21, 55,' ');
            printw("Start!");
            mvaddch(24, 58,'X');
            mvaddch((int)game->customPointer, 64,'<');


            for(int j = 49; j< 64; j++){
                mvchgat(9,j, 1,0,5,NULL);
            }
            for(int j = 49; j< 64; j++){
                mvchgat(12,j, 1,0,4,NULL);
            }
            for(int j = 49; j< 64; j++){
                mvchgat(15,j, 1,0,3,NULL);
            }
            for(int j = 49; j< 64; j++){
                mvchgat(18,j, 1,0,2,NULL);
            }
            for(int j = 49; j< 64; j++){
                mvchgat(21,j, 1,0,8,NULL);
            }
            for(int j = 49; j< 64; j++){
                mvchgat(24,j, 1,0,1,NULL);
            }
            for(int j = 9; j< 25; j++){
                mvchgat(j,64, 1,0,0,NULL);
            }

            mvaddch(28,2,' ');
            printw("*Enter, arrow keys");

        ;
    }

    //moldura
    mvaddch(0,0,ACS_ULCORNER);
    mvaddch(29,0,ACS_LLCORNER);
    mvaddch(0,119,ACS_URCORNER);
    mvaddch(29,119,ACS_LRCORNER);

    for(int i=1; i<119; i++){
        mvaddch(0,i,ACS_HLINE);
    }
    for(int i=1; i<119; i++){
        mvaddch(29,i,ACS_HLINE);
    }
    for(int i=1; i<29; i++){
        mvaddch(i,0,ACS_VLINE);
    }
    for(int i=1; i<29; i++){
        mvaddch(i,119,ACS_VLINE);
    }

    // Exemplos de print na tela

    // Exibe o conte�do na tela (stdscr), getch() tamb�m ativa um refresh
    refresh();
}

int main(int argc, char *argv[])
{
    srand(time(NULL));
    // estrutura com dados internos da aplica��o
    gameData game;


    // inicializa a tela pelo Curses e o estado inicial da aplica��o

    initScreen();
    initGame(&game);

    int * pressedKeys;
    pressedKeys = malloc(5*sizeof(int));




    // La�o principal sem retorno, pode ser removido para exibi��o direta de informa��o na tela
	while(1)
    {
        int c;
        int d = 0;
        while ((c = getch()) != ERR){
            if(d>4){
                d = 0;
            }
            pressedKeys[d]=c;
            d++;
        }



        // Gerencia entradas do usu�rio pelo teclado
        handleInputs(&game, pressedKeys);

        // Gerencia l�gica da aplica��o
        doUpdate(&game, pressedKeys);

        // Atualiza a tela
        drawScreen(&game, pressedKeys);

        // Controla o FPS da aplica��o
        napms(10);
    }

    // Encerra a tela inicializada em initScreen
    endwin();

	return 0;
}
