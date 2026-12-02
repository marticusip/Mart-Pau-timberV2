//  Timber.cpp. This file contains the 'main' function.


#include <SFML/Graphics.hpp>
#include <SFML/Audio.hpp>          // Per al so de la tallada (chop)
#include <array>
#include <vector>
#include <sstream>
#include <ctime>
#include <iostream>
#include <optional>
#include <string>                  // Per passar les rutes com a text
#include <fstream>                 // REPTE 8: llegir i escriure record.txt
#include <stdexcept>               // REPTE 8: excepcions (invalid_argument, out_of_range, runtime_error)

using namespace sf;


const float timeBarStartWidth = 400;
const float timeBarHeight = 80;
const int Xmax = 1920;
const int Ymax = 1080;
const int NUM_NPC = 7;                      // REPTE 2: 3 abelles + 4 núvols
const int NUM_BEES = 3;                     // REPTE 2: les primeres posicions de la taula són abelles
const int NUM_BRANCHES = 6;                 // Nombre de branques
const int INITIAL_LIVES = 3;                // VIDES: nombre de vides al començar una partida
const float TIME_EASY = 6.0f;               // REPTE 7: segons inicials en mode Fàcil
const float TIME_HARD = 3.0f;               // REPTE 7: segons inicials en mode Difícil
const std::string RECORD_FILE = "./record.txt";     // REPTE 8: fitxer del rècord (només un enter)


// Costat on pot estar el jugador o una branca
enum class Side {
    LEFT, RIGHT, NONE
};

// REPTE 7: mode de joc (només canvia el temps inicial)
enum class GameMode {
    EASY, HARD
};

const float AXE_POSITION_LEFT = 700;        // Posició x de la destral a l'esquerra
const float AXE_POSITION_RIGHT = 1075;      // Posició x de la destral a la dreta


struct NPC {
    Sprite sprite;
    bool   active;
    float  speed;
    int    maxHeight;
    int    maxSpeed;
    int    sentit;
    float  posicioInicialX;


    NPC(Texture& textureParam, int maxHeightParam, int maxSpeedParam, int sentiParam,
        float posicioInicialXParam)
        : sprite(textureParam), active(false), speed(0),
        maxHeight(maxHeightParam), maxSpeed(maxSpeedParam), sentit(sentiParam),
        posicioInicialX(posicioInicialXParam)
    {
    }
};

// REPTE 3: un arbre decoratiu del bosc
struct Tree {
    Sprite sprite;      // Imatge de l'arbre
    float  x;           // Posició horitzontal
    float  y;           // Posició vertical
    float  escala;      // Mida (1 = mida original)
    int    capa;        // 0 = darrere, 1 = davant

    Tree(Texture& textureParam, float xParam, float yParam, float escalaParam, int capaParam)
        : sprite(textureParam), x(xParam), y(yParam), escala(escalaParam), capa(capaParam)
    {
    }
};

const int NUM_TREES = 6;                    // REPTE 3: nombre d'arbres del bosc

// REPTE 6: una branca = la seva imatge + el seu costat (abans eren 2 arrays separats)
struct Branch {
    Sprite sprite;      // Imatge de la branca
    Side   side;        // LEFT, RIGHT o NONE

    Branch(Texture& textureParam)
        : sprite(textureParam), side(Side::NONE)
    {
    }
};

void updateNPC(NPC& npc, float dt);
void updateBranches(std::vector<Branch>& branches, int seed);      // REPTE 6: rep el vector
void updateBranchSprites(std::vector<Branch>& branches);           // REPTE 6: rep el vector
bool carregarTextura(Texture& textura, std::string ruta);     // REPTE 1: carrega i comprova una textura
void updateModeVisuals(GameMode mode, RectangleShape& btnEasy, RectangleShape& btnHard, Text& modeHud);   // REPTE 7: pinta el menú i l'indicador
void centrarText(Text& text, float x, float y);                    // REPTE 7: centra un text en un punt
int  readRecord();                                                 // REPTE 8: llegeix el rècord del fitxer
void writeRecord(int record);                                      // REPTE 8: desa el rècord al fitxer


int main()
{


    VideoMode vm({ Xmax, Ymax });                               // Create a video mode object
    RenderWindow window(vm, "Timber!!!", Style::Default);       // Create and open a window for the game




    Texture textureBackground;                                      // Create a texture to hold a graphic on the GPU
    if (!carregarTextura(textureBackground, "./graphics/background.png")) return -1;   // Si falla, aturem

    Sprite spriteBackground(textureBackground);                     // Create a sprite
    spriteBackground.setPosition({ 0, 0 });                         // Set the spriteBackground to cover the screen




    // Missatges de pantalla
    Font font;                                                      // Font buida
    if (!font.openFromFile("./fonts/KOMIKAP_.ttf"))                 // Intentem obrir la font
    {
        std::cout << "ERROR: no s'ha pogut carregar ./fonts/KOMIKAP_.ttf\n";   // Missatge d'error
        return -1;                                                  // Aturem el programa
    }
    std::cout << "OK: ./fonts/KOMIKAP_.ttf carregat\n";             // Missatge de confirmació

    Text messageText(font);
    messageText.setString("Press Enter to start!");
    messageText.setCharacterSize(75);
    messageText.setFillColor(Color::White);


    Text scoreText(font);
    scoreText.setCharacterSize(100);
    scoreText.setString("Score = 0");
    scoreText.setFillColor(Color::White);
    scoreText.setPosition({ 20, 20 });

    // VIDES: text de les vides (HUD, dalt a la dreta)
    Text livesText(font);
    livesText.setCharacterSize(100);
    livesText.setString("Vides = " + std::to_string(INITIAL_LIVES));
    livesText.setFillColor(Color::White);
    livesText.setPosition({ 1350, 20 });

    // FPS: text dels fotogrames per segon (sota les vides)
    Text fpsText(font);
    fpsText.setCharacterSize(50);
    fpsText.setString("FPS = 0");
    fpsText.setFillColor(Color::White);
    fpsText.setPosition({ 1350, 130 });

    // REPTE 8: text del rècord (HUD, a sota del score)
    Text recordText(font);
    recordText.setCharacterSize(50);
    recordText.setString("Record = 0");
    recordText.setFillColor(Color::White);
    recordText.setPosition({ 20, 130 });

    // Centrar el missatge a la pantalla
    FloatRect textRect = messageText.getLocalBounds();

    messageText.setOrigin({
        textRect.position.x + textRect.size.x / 2.0f,
        textRect.position.y + textRect.size.y / 2.0f
        });
    messageText.setPosition({ Xmax / 2.0f, Ymax / 2.0f });




    // ---------- REPTE 7: MODE DE JOC ----------
    GameMode mode = GameMode::EASY;                                 // Comencem en mode Fàcil
    float initialTime = TIME_EASY;                                  // Temps inicial segons el mode

    // Panell semitransparent del menú (només es veu en pausa)
    RectangleShape modePanel(Vector2f(700, 230));                   // Mida del panell
    modePanel.setFillColor(Color(0, 0, 0, 170));                    // Negre semitransparent
    modePanel.setOutlineColor(Color::White);                        // Vora blanca
    modePanel.setOutlineThickness(3);
    modePanel.setPosition({ 610, 640 });                            // Centrat sota el missatge

    // Títol del menú
    Text modeTitle(font);
    modeTitle.setCharacterSize(40);
    modeTitle.setFillColor(Color::Yellow);
    modeTitle.setString("TRIA EL MODE (1 / 2)");
    centrarText(modeTitle, 960, 670);

    // Botó Fàcil
    RectangleShape btnEasy(Vector2f(300, 110));
    btnEasy.setPosition({ 640, 705 });

    Text btnEasyText(font);
    btnEasyText.setCharacterSize(40);
    btnEasyText.setFillColor(Color::White);
    btnEasyText.setString("1 - FACIL\n6 segons");
    centrarText(btnEasyText, 790, 760);                             // Centre del botó

    // Botó Difícil
    RectangleShape btnHard(Vector2f(300, 110));
    btnHard.setPosition({ 980, 705 });

    Text btnHardText(font);
    btnHardText.setCharacterSize(40);
    btnHardText.setFillColor(Color::White);
    btnHardText.setString("2 - DIFICIL\n3 segons");
    centrarText(btnHardText, 1130, 760);                            // Centre del botó

    // Indicador de dificultat al HUD (sempre visible, sota el rècord)
    Text modeHud(font);
    modeHud.setCharacterSize(50);
    modeHud.setPosition({ 20, 190 });

    updateModeVisuals(mode, btnEasy, btnHard, modeHud);             // Colors inicials




    // Noves variables - fora del bucle
    bool paused = true;
    bool partidaEnCurs = false;                                     // REPTE 7: true si hi ha una partida començada (pausada o no)
    int score = 0;
    int lives = INITIAL_LIVES;                                      // VIDES: vides que queden
    float fpsTimer = 0.0f;                                          // FPS: temps acumulat
    int fpsFrames = 0;                                              // FPS: fotogrames comptats




    // Barra del temps - fora del bucle (si no, es reinicia a cada frame)
    float timeRemaining = initialTime;                              // Segons que queden

    RectangleShape timeBar(Vector2f(timeBarStartWidth, timeBarHeight));     // Rectangle de la barra
    timeBar.setFillColor(Color::Red);                                       // Color vermell
    timeBar.setPosition({ Xmax / 2 - timeBarStartWidth / 2, 980 });         // Centrada a baix (x = 760)

    // REPTE 7: l'escala de la barra es manté igual en els dos modes (400 / 6),
    // així en mode Difícil la barra comença a la meitat
    float timeBarWidthPerSecond = timeBarStartWidth / TIME_EASY;            // Píxels per segon




    Texture textureTree;                                // Make a tree sprite
    if (!carregarTextura(textureTree, "./graphics/tree.png")) return -1;

    Sprite spriteTree(textureTree);
    spriteTree.setPosition({ 810, 0 });


    // ---------- REPTE 3: BOSC D'ARBRES ----------
    Tree trees[NUM_TREES] = {                               // Array estàtic d'arbres
        Tree(textureTree, 50, 380, 0.5f, 0),                // Darrere, esquerra
        Tree(textureTree, 420, 380, 0.5f, 0),               // Darrere, esquerra
        Tree(textureTree, 1450, 380, 0.5f, 0),              // Darrere, dreta
        Tree(textureTree, 1720, 380, 0.5f, 0),              // Darrere, dreta
        Tree(textureTree, 150, 230, 0.8f, 1),               // Davant, esquerra
        Tree(textureTree, 1550, 230, 0.8f, 1)               // Davant, dreta
    };

    for (int i = 0; i < NUM_TREES; i++)                     // Configurem tots els arbres
    {
        trees[i].sprite.setPosition({ trees[i].x, trees[i].y });          // Posició
        trees[i].sprite.setScale({ trees[i].escala, trees[i].escala });   // Mida
    }




    Texture textureBee;                                 // Bee texture
    if (!carregarTextura(textureBee, "./graphics/bee.png")) return -1;

    Texture textureCloud;                               // 1 texture for the 3 clouds
    if (!carregarTextura(textureCloud, "./graphics/cloud.png")) return -1;




    NPC NPCTable[NUM_NPC] = {

        NPC(textureBee, 1000, 400, -1, 2000),       // Abella 1: va cap a l'esquerra
        NPC(textureBee, 800, 300, 1, -200),         // REPTE 2 - Abella 2: va cap a la dreta
        NPC(textureBee, 600, 500, -1, 2000),        // REPTE 2 - Abella 3: més ràpida
        NPC(textureCloud, 100, 200, 1, -200),       // Núvol 1
        NPC(textureCloud, 250, 250, 1, -200),       // Núvol 2
        NPC(textureCloud, 500, 300, 1, -200),       // Núvol 3
        NPC(textureCloud, 400, 150, -1, 2000)       // REPTE 2 - Núvol 4: va cap a l'esquerra
    };




    // ---------- BRANQUES ----------
    Texture textureBranch;                              // 1 textura per a les 6 branques
    if (!carregarTextura(textureBranch, "./graphics/branch.png")) return -1;

    std::vector<Branch> branches;                       // REPTE 6: un sol vector d'estructures

    for (int i = 0; i < NUM_BRANCHES; i++) {
        branches.push_back(Branch(textureBranch));      // REPTE 6: afegim una branca (side = NONE)
    }

    for (Branch& b : branches) {                        // REPTE 6: for per interval
        b.sprite.setOrigin({ 220, 20 });                // Origen al centre per poder-la girar
        b.sprite.setPosition({ -2000, -2000 });         // Amagada fora de la pantalla
    }




    // ---------- JUGADOR ----------
    Texture texturePlayer;
    if (!carregarTextura(texturePlayer, "./graphics/player2.png")) return -1;   // El nostre asset

    Sprite spritePlayer(texturePlayer);
    spritePlayer.setPosition({ 675, 720 });             // Comença a l'esquerra

    Side playerSide = Side::LEFT;                       // Costat del jugador




    // ---------- LÀPIDA (RIP) ----------
    Texture textureRIP;
    if (!carregarTextura(textureRIP, "./graphics/rip.png")) return -1;

    Sprite spriteRIP(textureRIP);
    spriteRIP.setPosition({ 600, 2000 });               // Amagada a sota de la pantalla




    // ---------- DESTRAL ----------
    Texture textureAxe;
    if (!carregarTextura(textureAxe, "./graphics/axe.png")) return -1;

    Sprite spriteAxe(textureAxe);
    spriteAxe.setPosition({ AXE_POSITION_LEFT, 830 });  // Al costat del jugador




    // ---------- TRONC ----------
    Texture textureLog;
    if (!carregarTextura(textureLog, "./graphics/log.png")) return -1;

    Sprite spriteLog(textureLog);
    spriteLog.setPosition({ 810, 720 });

    bool logActive = false;                             // El tronc s'està movent?
    float logSpeedX = 1000;                             // Velocitat horitzontal
    float logSpeedY = -1500;                            // Velocitat vertical




    // ---------- SO ----------
    SoundBuffer chopBuffer;
    if (!chopBuffer.loadFromFile("./sound/chop.wav"))   // Intentem carregar el so
    {
        std::cout << "ERROR: no s'ha pogut carregar ./sound/chop.wav\n";   // Missatge d'error
        return -1;                                      // Aturem el programa
    }
    std::cout << "OK: ./sound/chop.wav carregat\n";     // Missatge de confirmació
    Sound chop(chopBuffer);                             // So de la tallada




    // REPTE 8: llegim el rècord una sola vegada, abans del bucle principal
    int record = readRecord();
    recordText.setString("Record = " + std::to_string(record));

    // Seed the random number generator with the time
    srand((int)time(0));

    // Variables to control time itself
    Clock clock;




    while (window.isOpen())
    {


        while (const std::optional event = window.pollEvent())
        {
            if (event->is<sf::Event::Closed>())
            {
                window.close();
            }
            else if (const auto* keyPressed = event->getIf<sf::Event::KeyPressed>())
            {
                if (keyPressed->scancode == sf::Keyboard::Scancode::Escape)      // Tancar amb Escape
                {
                    window.close();
                }

                // REPTE 7: triar el mode només mentre el joc està en pausa (1 = Fàcil, 2 = Difícil)
                if (paused && (keyPressed->scancode == sf::Keyboard::Scancode::Num1 ||
                    keyPressed->scancode == sf::Keyboard::Scancode::Num2))
                {
                    GameMode nouMode = mode;                            // Per defecte, el mateix

                    switch (keyPressed->scancode)                       // REPTE 7: menú amb switch
                    {
                    case sf::Keyboard::Scancode::Num1:
                        nouMode = GameMode::EASY;
                        break;
                    case sf::Keyboard::Scancode::Num2:
                        nouMode = GameMode::HARD;
                        break;
                    default:
                        break;
                    }

                    if (nouMode != mode)                                // Només si canvia de debò
                    {
                        mode = nouMode;

                        switch (mode)                                   // REPTE 7: temps segons el mode
                        {
                        case GameMode::EASY: initialTime = TIME_EASY; break;
                        case GameMode::HARD: initialTime = TIME_HARD; break;
                        }

                        updateModeVisuals(mode, btnEasy, btnHard, modeHud);   // Repintar menú i HUD

                        if (partidaEnCurs)                              // Canviar de mode a mig joc = nova partida
                        {
                            partidaEnCurs = false;                      // Ja no es pot reprendre
                            messageText.setString("Press Enter to start!");
                            textRect = messageText.getLocalBounds();    // Recentrar el nou text
                            messageText.setOrigin({
                                textRect.position.x + textRect.size.x / 2.0f,
                                textRect.position.y + textRect.size.y / 2.0f
                                });
                        }
                    }
                }

                // REPTE 7: Enter mentre es juga = pausar
                if (keyPressed->scancode == sf::Keyboard::Scancode::Enter && !paused)
                {
                    paused = true;
                    messageText.setString("PAUSA\nEnter per continuar");
                    textRect = messageText.getLocalBounds();            // Recentrar el nou text
                    messageText.setOrigin({
                        textRect.position.x + textRect.size.x / 2.0f,
                        textRect.position.y + textRect.size.y / 2.0f
                        });
                }

                // REPTE 7: Enter en pausa amb partida començada = reprendre (sense reiniciar)
                else if (keyPressed->scancode == sf::Keyboard::Scancode::Enter && paused && partidaEnCurs)
                {
                    paused = false;
                }

                else if (keyPressed->scancode == sf::Keyboard::Scancode::Enter && paused)       // Enter = nova partida
                {
                    paused = false;             // Reprendre el joc
                    partidaEnCurs = true;       // REPTE 7: ara hi ha una partida en curs
                    score = 0;                  // Reiniciar el marcador
                    timeRemaining = initialTime;    // REPTE 7: temps inicial segons el mode

                    lives = INITIAL_LIVES;      // VIDES: restaurar les 3 vides
                    livesText.setString("Vides = " + std::to_string(lives));

                    for (Branch& b : branches) {                // REPTE 6: for per interval
                        b.side = Side::NONE;                    // Branques buides
                    }

                    spriteRIP.setPosition({ 675, 2000 });       // RIP fora de la pantalla
                    spritePlayer.setPosition({ 675, 720 });     // Jugador a l'esquerra
                    playerSide = Side::LEFT;
                    spriteAxe.setPosition({ AXE_POSITION_LEFT, 830 });

                    logActive = false;                          // Tronc quiet al seu lloc
                    spriteLog.setPosition({ 810, 720 });
                }

                if (!paused && keyPressed->scancode == sf::Keyboard::Scancode::Left)       // Tallar amb Left
                {
                    playerSide = Side::RIGHT;                               // Jugador a la dreta
                    spritePlayer.setPosition({ 1200, 720 });
                    spriteAxe.setPosition({ AXE_POSITION_RIGHT, 830 });

                    score++;                                                // +1 punt
                    timeRemaining += (2 / score) + .15;                     // Afegir temps

                    updateBranches(branches, score);                        // REPTE 6: baixar les branques

                    spriteLog.setPosition({ 810, 720 });                    // Tronc
                    logSpeedX = -5000;                                      // Tronc cap a l'esquerra
                    logActive = true;

                    chop.play();                                            // So
                }

                if (!paused && keyPressed->scancode == sf::Keyboard::Scancode::Right)      // Tallar amb Right
                {
                    playerSide = Side::LEFT;                                // Jugador a l'esquerra
                    spritePlayer.setPosition({ 675, 720 });
                    spriteAxe.setPosition({ AXE_POSITION_LEFT, 830 });

                    score++;                                                // +1 punt
                    timeRemaining += (2 / score) + .15;                     // Afegir temps

                    updateBranches(branches, score);                        // REPTE 6: baixar les branques

                    spriteLog.setPosition({ 810, 720 });                    // Tronc
                    logSpeedX = 5000;                                       // Tronc cap a la dreta
                    logActive = true;

                    chop.play();                                            // So
                }
            }
        }



        // Measure time (cada frame, encara que estigui en pausa)
        Time dt = clock.restart();

        // FPS: comptem fotogrames i actualitzem el text cada 0,5 segons
        fpsFrames++;
        fpsTimer += dt.asSeconds();
        if (fpsTimer >= 0.5f) {
            int fps = (int)(fpsFrames / fpsTimer);
            fpsText.setString("FPS = " + std::to_string(fps));
            fpsTimer = 0.0f;
            fpsFrames = 0;
        }

        if (!paused) {
            // Entitats mòbils
            for (int i = 0; i < NUM_NPC; i++) {
                updateNPC(NPCTable[i], dt.asSeconds());
            }

            // El score ja no puja cada frame, només s'actualitza el text
            std::stringstream ss;
            ss << "Score = " << score;
            scoreText.setString(ss.str());

            // Restar el temps del frame
            timeRemaining -= dt.asSeconds();

            // Que no baixi de 0 (si no, la barra tindria amplada negativa)
            if (timeRemaining < 0) {
                timeRemaining = 0;
            }

            // Actualitzar l'amplada de la barra
            timeBar.setSize(Vector2f(
                timeBarWidthPerSecond * timeRemaining, timeBarHeight
            ));

            // Condició de Game Over
            if (timeRemaining <= 0) {
                paused = true;
                partidaEnCurs = false;                               // REPTE 7: partida acabada

                if (score > record) {                                // REPTE 8: nou rècord
                    record = score;
                    writeRecord(record);
                    recordText.setString("Record = " + std::to_string(record));
                }

                messageText.setString("Out of time!");
                textRect = messageText.getLocalBounds();             // Recentrar el nou text
                messageText.setOrigin({
                    textRect.position.x + textRect.size.x / 2.0f,
                    textRect.position.y + textRect.size.y / 2.0f
                    });
            }

            // Posar els sprites de les branques segons les dades
            updateBranchSprites(branches);                          // REPTE 6

            // Tronc volant
            if (logActive) {
                Vector2f p = spriteLog.getPosition();
                p.x += logSpeedX * dt.asSeconds();                  // Es mou en horitzontal
                p.y += logSpeedY * dt.asSeconds();                  // I cap amunt
                spriteLog.setPosition(p);

                // Si surt de la pantalla, torna al seu lloc i s'atura
                if (p.x < -100 || p.x > 2000) {
                    logActive = false;
                    spriteLog.setPosition({ 810, 720 });
                }
            }

            // Derrota: la branca de baix és al costat del jugador
            if (branches[5].side == playerSide) {                   // REPTE 6: abans branchPositions[5]
                lives--;                                             // VIDES: perdem una vida
                livesText.setString("Vides = " + std::to_string(lives));

                if (lives <= 0) {
                    // VIDES: sense vides -> Game Over (el codi original de derrota)
                    paused = true;
                    partidaEnCurs = false;                           // REPTE 7: partida acabada

                    if (score > record) {                            // REPTE 8: nou rècord
                        record = score;
                        writeRecord(record);
                        recordText.setString("Record = " + std::to_string(record));
                    }

                    spriteRIP.setPosition({ 525, 760 });             // Mostrar la làpida
                    spritePlayer.setPosition({ 2000, 660 });         // Amagar el jugador

                    messageText.setString("SQUISHED!");
                    textRect = messageText.getLocalBounds();         // Recentrar el nou text
                    messageText.setOrigin({
                        textRect.position.x + textRect.size.x / 2.0f,
                        textRect.position.y + textRect.size.y / 2.0f
                        });
                }
                else {
                    // VIDES: encara en queden -> traiem la branca que ha aixafat el jugador
                    // (si no, es repetiria a cada frame i perdria totes les vides de cop)
                    branches[5].side = Side::NONE;                   // REPTE 6
                    updateBranchSprites(branches);                   // REPTE 6
                }
            }
        }


        window.clear();
        window.draw(spriteBackground);

        for (int i = 0; i < NUM_TREES; i++)        // REPTE 3: arbres del darrere (capa 0)
        {
            if (trees[i].capa == 0)
            {
                window.draw(trees[i].sprite);
            }
        }

        for (int i = NUM_BEES; i < NUM_NPC; i++)   // REPTE 2: núvols (darrere de l'arbre)
        {
            window.draw(NPCTable[i].sprite);
        }

        for (int i = 0; i < NUM_TREES; i++)        // REPTE 3: arbres del davant (capa 1)
        {
            if (trees[i].capa == 1)
            {
                window.draw(trees[i].sprite);
            }
        }

        for (Branch& b : branches)                 // REPTE 6: for per interval per dibuixar les branques
        {
            window.draw(b.sprite);
        }

        window.draw(spriteTree);
        window.draw(spritePlayer);                 // Jugador
        window.draw(spriteAxe);                    // Destral
        window.draw(spriteLog);                    // Tronc volant
        window.draw(spriteRIP);                    // Làpida
        for (int i = 0; i < NUM_BEES; i++)         // REPTE 2: abelles (davant de l'arbre)
        {
            window.draw(NPCTable[i].sprite);
        }

        window.draw(scoreText);
        window.draw(recordText);                   // REPTE 8: dibuixar el rècord
        window.draw(livesText);                    // VIDES: dibuixar les vides
        window.draw(fpsText);                      // FPS: dibuixar els fotogrames per segon
        window.draw(modeHud);                      // REPTE 7: indicador de dificultat (sempre)

        // dibuixar la barra del temps
        window.draw(timeBar);

        if (paused) {
            window.draw(messageText);

            window.draw(modePanel);                // REPTE 7: menú de modes (només en pausa)
            window.draw(modeTitle);
            window.draw(btnEasy);
            window.draw(btnEasyText);
            window.draw(btnHard);
            window.draw(btnHardText);
        }


        window.display();
    }

    return 0;
}



// REPTE 1: carrega una textura i diu per consola si ha anat bé o no
bool carregarTextura(Texture& textura, std::string ruta)
{
    if (!textura.loadFromFile(ruta))                                // Si la càrrega falla
    {
        std::cout << "ERROR: no s'ha pogut carregar " << ruta << "\n";   // Missatge d'error
        return false;                                               // Avisem que ha fallat
    }
    std::cout << "OK: " << ruta << " carregat\n";                   // Missatge de confirmació
    return true;                                                    // Tot correcte
}



// REPTE 8: llegeix el rècord de record.txt
// Cas 1: el fitxer no existeix (primera vegada) -> rècord 0
// Cas 2: el fitxer està buit                     -> rècord 0
// Cas 3: el fitxer està malmès (no és un número) -> rècord 0
int readRecord()
{
    std::ifstream file(RECORD_FILE);                                // Intentem obrir el fitxer

    if (!file.is_open())                                            // Cas 1: primera vegada
    {
        std::cout << "INFO: " << RECORD_FILE << " no existeix (primera partida). Record = 0\n";
        return 0;
    }

    std::string linia;                                              // Primera línia del fitxer
    std::getline(file, linia);

    try
    {
        if (linia.empty())                                          // Cas 2: fitxer buit
            throw std::runtime_error("el fitxer esta buit");

        int record = std::stoi(linia);                              // Text -> enter (pot llançar excepció)

        if (record < 0)                                             // Un rècord negatiu no té sentit
            throw std::out_of_range("el record es negatiu");

        std::cout << "OK: record " << record << " llegit de " << RECORD_FILE << "\n";
        return record;
    }
    catch (const std::invalid_argument&)                            // Cas 3: no és un número ("hola")
    {
        std::cout << "AVIS: " << RECORD_FILE << " esta malmes (no es un numero). Record = 0\n";
    }
    catch (const std::out_of_range& e)                              // Número massa gran o negatiu
    {
        std::cout << "AVIS: " << RECORD_FILE << " no valid (" << e.what() << "). Record = 0\n";
    }
    catch (const std::runtime_error& e)                             // Fitxer buit
    {
        std::cout << "AVIS: " << RECORD_FILE << " no valid (" << e.what() << "). Record = 0\n";
    }

    return 0;                                                       // En qualsevol error, comencem a 0
}



// REPTE 8: desa el rècord a record.txt (el crea si no existeix)
void writeRecord(int record)
{
    std::ofstream file(RECORD_FILE);                                // Sobreescriu el contingut

    if (!file)                                                      // No s'ha pogut obrir
    {
        std::cout << "ERROR: no s'ha pogut escriure " << RECORD_FILE << "\n";
        return;
    }

    file << record;                                                 // Només un número enter
    std::cout << "OK: nou record " << record << " desat a " << RECORD_FILE << "\n";
}



// REPTE 7: ressalta el botó del mode triat i actualitza l'indicador del HUD
void updateModeVisuals(GameMode mode, RectangleShape& btnEasy, RectangleShape& btnHard, Text& modeHud)
{
    Color apagat(60, 60, 60, 200);                                  // Gris per al botó no triat

    // Primer, els dos botons apagats
    btnEasy.setFillColor(apagat);
    btnEasy.setOutlineColor(Color(150, 150, 150));
    btnEasy.setOutlineThickness(2);
    btnHard.setFillColor(apagat);
    btnHard.setOutlineColor(Color(150, 150, 150));
    btnHard.setOutlineThickness(2);

    // Després, encenem el del mode triat
    switch (mode)
    {
    case GameMode::EASY:
        btnEasy.setFillColor(Color(40, 160, 60));                   // Verd
        btnEasy.setOutlineColor(Color::White);
        btnEasy.setOutlineThickness(5);
        modeHud.setString("MODE: FACIL");
        modeHud.setFillColor(Color(80, 220, 100));                  // Verd clar
        break;

    case GameMode::HARD:
        btnHard.setFillColor(Color(190, 40, 40));                   // Vermell
        btnHard.setOutlineColor(Color::White);
        btnHard.setOutlineThickness(5);
        modeHud.setString("MODE: DIFICIL");
        modeHud.setFillColor(Color(255, 90, 90));                   // Vermell clar
        break;
    }
}



// REPTE 7: posa l'origen d'un text al seu centre i el col·loca al punt (x, y)
void centrarText(Text& text, float x, float y)
{
    FloatRect r = text.getLocalBounds();
    text.setOrigin({
        r.position.x + r.size.x / 2.0f,
        r.position.y + r.size.y / 2.0f
        });
    text.setPosition({ x, y });
}



void updateNPC(NPC& npc, float dt)
{
    if (!npc.active) {
        npc.speed = ((rand() % npc.maxSpeed) + npc.maxSpeed / 2) * npc.sentit;
        float height = rand() % npc.maxHeight;
        npc.sprite.setPosition({ npc.posicioInicialX, height });
        npc.active = true;
    }

    else {
        npc.sprite.setPosition({
        npc.sprite.getPosition().x + npc.speed * dt,
        npc.sprite.getPosition().y
            });

        if (npc.sprite.getPosition().x < -200 ||
            npc.sprite.getPosition().x > 2000)
            npc.active = false;
    }

}



// Baixa totes les branques una posició i en crea una de nova a dalt
// REPTE 6: rep el vector d'estructures
void updateBranches(std::vector<Branch>& branches, int seed)
{
    for (int j = static_cast<int>(branches.size()) - 1; j > 0; j--)// De 5 cap a 1 (aquí cal l'índex per a j - 1)
        branches[j].side = branches[j - 1].side;        // Rep el costat de la de sobre

    int r = rand() % 5;                                 // Número aleatori de 0 a 4
    switch (r) {
    case 0: branches[0].side = Side::LEFT; break;       // 20% esquerra
    case 1: branches[0].side = Side::RIGHT; break;      // 20% dreta
    default: branches[0].side = Side::NONE;             // 60% sense branca
    }
}



// Col·loca cada sprite de branca segons el seu Side
// REPTE 6: rep el vector d'estructures
void updateBranchSprites(std::vector<Branch>& branches)
{
    float height = 0;                                   // Alçada de la primera branca

    for (Branch& b : branches) {                        // REPTE 6: for per interval
        if (b.side == Side::LEFT) {
            b.sprite.setPosition({ 610, height });
            b.sprite.setRotation(degrees(180));         // Girada cap a l'esquerra
        }
        else if (b.side == Side::RIGHT) {
            b.sprite.setPosition({ 1330, height });
            b.sprite.setRotation(degrees(0));           // Cap a la dreta
        }
        else {
            b.sprite.setPosition({ 3000, height });     // Fora de la pantalla
        }

        height += 150;                                  // Separació vertical
    }
}