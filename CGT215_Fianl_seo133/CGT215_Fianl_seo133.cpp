#include <iostream>           // 콘솔에 메시지를 출력한다.
#include <SFML/Graphics.hpp>  // 게임 창, 도형, 글자, 키보드를 사용한다.
#include <SFPhysics.h>        // 공의 움직임과 충돌을 계산한다.
#include <vector>             // 선생님 예제에 있는 헤더다.
#include <SFML/Audio.hpp>     // 효과음을 재생한다.

using namespace std;
using namespace sf;
using namespace sfp;

const float KB_SPEED = 0.35f; // 패들이 1밀리초에 움직이는 거리
const int TOP = 70;           // 경기장 위쪽 경계
const int BOTTOM = 530;       // 경기장 아래쪽 경계
const int NORMAL = 80;        // 평소 패들 길이
const int LONG = 140;         // 아이템을 먹었을 때 패들 길이


// 사각형의 크기와 중심 위치를 정한다.
void SetBox(PhysicsRectangle& box, float width, float height, float x, float y) {
    box.setSize(Vector2f(width, height)); // 가로와 세로 길이를 정한다.
    box.setCenter(Vector2f(x, y));        // 사각형의 중심을 옮긴다.
}


// 선생님의 MoveCrossbow()와 같은 방식으로 패들을 움직인다.
void MovePaddle(PhysicsRectangle& paddle, int elapsedMS,
    Keyboard::Key upKey, Keyboard::Key downKey) {
    Vector2f pos = paddle.getCenter();    // 현재 패들 위치를 읽는다.

    if (Keyboard::isKeyPressed(upKey)) {
        pos.y = pos.y - KB_SPEED * elapsedMS; // 위로 이동한다.
    }

    if (Keyboard::isKeyPressed(downKey)) {
        pos.y = pos.y + KB_SPEED * elapsedMS; // 아래로 이동한다.
    }

    float half = paddle.getSize().y / 2;  // 패들 중심에서 끝까지의 거리다.

    if (pos.y - half < TOP) {
        pos.y = TOP + half;               // 패들이 위쪽 벽을 넘지 않게 한다.
    }

    if (pos.y + half > BOTTOM) {
        pos.y = BOTTOM - half;            // 패들이 아래쪽 벽을 넘지 않게 한다.
    }

    paddle.setCenter(pos);                // 계산한 위치를 적용한다.
}


// 공이 패들에 맞았는지 확인하고, 맞은 위치에 따라 돌려보낸다.
void HitPaddle(PhysicsRectangle& ball, PhysicsRectangle& paddle,
    float oldX, int direction, Sound& hitSound) {
    Vector2f ballPos = ball.getCenter();       // 공의 현재 위치
    Vector2f paddlePos = paddle.getCenter();   // 패들의 현재 위치
    float half = paddle.getSize().y / 2;       // 패들 길이의 절반
    bool crossed = false;                      // 공이 패들 앞면에 도착했는지

    // 공과 패들의 너비가 각각 12라서 중심끼리 12픽셀 떨어지면 닿는다.
    float face = paddlePos.x + direction * 12;

    if (direction == 1 && oldX >= face && ballPos.x <= face) {
        crossed = true;                        // 공이 왼쪽 패들 앞면을 지났다.
    }

    if (direction == -1 && oldX <= face && ballPos.x >= face) {
        crossed = true;                        // 공이 오른쪽 패들 앞면을 지났다.
    }

    float difference = ballPos.y - paddlePos.y; // 공과 패들 중앙의 높이 차이

    if (crossed && difference >= -half - 6 && difference <= half + 6) {
        float offset = difference / half;      // 중앙은 0, 위쪽은 음수, 아래쪽은 양수다.

        if (offset < -1) offset = -1;          // 위쪽 끝에서의 반사 각도를 제한한다.
        if (offset > 1) offset = 1;            // 아래쪽 끝에서의 반사 각도를 제한한다.

        ball.setCenter(Vector2f(face, ballPos.y)); // 공을 패들 앞에 놓는다.
        ball.setVelocity(Vector2f(direction * 0.35f, offset * 0.35f)); // 맞은 위치에 따라 반사한다.
        hitSound.play();                       // 패들에 맞는 순간 효과음을 낸다.
    }
}


// 아이템 하나의 이동, 획득, 5초 타이머를 처리한다.
void UpdateItem(PhysicsRectangle& item, PhysicsRectangle& paddle,
    bool& active, int& boostMS, int direction,
    int elapsedMS, Sound& hitSound) {
    if (boostMS > 0) {
        boostMS = boostMS - elapsedMS;          // 남은 강화 시간을 줄인다.

        if (boostMS <= 0) {
            boostMS = 0;
            paddle.setSize(Vector2f(12, NORMAL)); // 5초가 지나면 기본 길이로 돌아온다.
        }
    }

    if (active) {
        Vector2f pos = item.getCenter();        // 아이템 위치를 읽는다.
        pos.x = pos.x + direction * 0.08f * elapsedMS; // 자기 쪽 패들을 향해 이동한다.
        item.setCenter(pos);                    // 새 위치를 적용한다.

        Vector2f paddlePos = paddle.getCenter();
        float half = paddle.getSize().y / 2;

        // 아이템의 반쪽 너비는 8, 패들의 반쪽 너비는 6이다.
        bool touchX = pos.x >= paddlePos.x - 14 && pos.x <= paddlePos.x + 14;
        bool touchY = pos.y >= paddlePos.y - half - 8 && pos.y <= paddlePos.y + half + 8;

        if (touchX && touchY) {
            active = false;                     // 먹은 아이템을 숨긴다.
            boostMS = 5000;                     // 강화 시간을 5초로 정한다.
            paddle.setSize(Vector2f(12, LONG));  // 패들의 길이를 늘린다.

            if (paddlePos.y < TOP + LONG / 2) {
                paddlePos.y = TOP + LONG / 2;    // 늘어난 패들의 위쪽 끝을 경기장 안에 둔다.
            }

            if (paddlePos.y > BOTTOM - LONG / 2) {
                paddlePos.y = BOTTOM - LONG / 2; // 아래쪽 끝도 경기장 안에 둔다.
            }

            paddle.setCenter(paddlePos);
            hitSound.play();                    // 아이템 획득 소리를 낸다.
        }

        if (pos.x < -8 || pos.x > 808) {
            active = false;                     // 놓친 아이템이 화면 밖으로 나가면 숨긴다.
        }
    }
}


// 선생님이 scoreText를 그리던 과정을 함수로 묶었다.
void DrawText(RenderWindow& window, Font& font, string words, float x, float y) {
    Text text;                                  // 글자 객체를 만든다.
    text.setString(words);                      // 표시할 내용을 넣는다.
    text.setFont(font);                         // 글꼴을 지정한다.
    text.setPosition(Vector2f(x, y));           // 글자 위치를 정한다.
    window.draw(text);                          // 창에 글자를 그린다.
}


int main() {
    RenderWindow window(VideoMode(800, 600), "Pong"); // 800 × 600 게임 창을 연다.
    World world(Vector2f(0, 0));                      // 중력이 없는 물리 세계를 만든다.

    int leftScore = 0;                          // 왼쪽 선수 점수
    int rightScore = 0;                         // 오른쪽 선수 점수
    bool playing = false;                       // 처음에는 서브를 기다린다.
    bool gameOver = false;                      // 아직 경기가 끝나지 않았다.
    bool spaceWasDown = false;                  // Space를 누르고 있을 때 연속 서브를 막는다.
    int serveDirection = 1;                     // 첫 서브는 오른쪽으로 보낸다.


    // 효과음: 선생님의 balloonpop.ogg 사용 방식
    SoundBuffer popBuffer;                      // 효과음 파일을 담을 공간
    if (!popBuffer.loadFromFile("balloonpop.ogg")) {
        cout << "Could not load balloonpop.ogg" << endl;
    }

    Sound popSound;                             // 소리를 재생할 객체
    popSound.setBuffer(popBuffer);              // 불러온 효과음을 연결한다.


    // 글꼴
    Font font;
    if (!font.loadFromFile("arial.ttf")) {       // 먼저 수업 프로젝트의 글꼴을 찾는다.
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            cout << "Could not load Arial." << endl;
            return 1;                           // 두 위치 모두에서 글꼴을 찾지 못하면 종료한다.
        }
    }


    // 패들 두 개
    PhysicsRectangle leftPaddle;
    SetBox(leftPaddle, 12, NORMAL, 40, 300);     // 왼쪽 패들을 놓는다.

    PhysicsRectangle rightPaddle;
    SetBox(rightPaddle, 12, NORMAL, 760, 300);   // 오른쪽 패들을 놓는다.


    // 위쪽 벽과 아래쪽 벽
    PhysicsRectangle topWall;
    SetBox(topWall, 800, 4, 400, TOP - 2);
    topWall.setStatic(true);                    // 공이 맞아도 벽이 움직이지 않는다.
    world.AddPhysicsBody(topWall);              // 물리 세계에 등록한다.

    PhysicsRectangle bottomWall;
    SetBox(bottomWall, 800, 4, 400, BOTTOM + 2);
    bottomWall.setStatic(true);
    world.AddPhysicsBody(bottomWall);


    // 추가 기능 1: 중앙 장애물
    PhysicsRectangle obstacle;
    SetBox(obstacle, 50, 50, 400, 300);          // 경기장 중앙에 정사각형을 놓는다.
    obstacle.setStatic(true);                   // 장애물을 고정한다.
    world.AddPhysicsBody(obstacle);             // 공이 장애물에 맞으면 반사된다.


    // 공
    PhysicsRectangle ball;
    SetBox(ball, 10, 10, 400, 210);             // 장애물보다 위에서 서브한다.
    ball.setVelocity(Vector2f(0, 0));           // 서브 전에는 멈춰 있다.
    world.AddPhysicsBody(ball);

    // 선생님의 balloon.onCollision처럼 충돌 순간에 효과음을 재생한다.
    ball.onCollision = [&topWall, &bottomWall, &obstacle, &popSound]
    (PhysicsBodyCollisionResult result) {
        if (result.object2 == topWall ||
            result.object2 == bottomWall ||
            result.object2 == obstacle) {
            popSound.play();
        }
        };


    // 추가 기능 2: 양쪽으로 이동하는 패들 강화 아이템
    PhysicsRectangle leftItem;
    SetBox(leftItem, 15, 15, 360, 200);

    PhysicsRectangle rightItem;
    SetBox(rightItem, 15, 15, 440, 400);

    bool leftActive = false;                    // 처음에는 왼쪽 아이템을 숨긴다.
    bool rightActive = false;                   // 처음에는 오른쪽 아이템을 숨긴다.
    int leftBoostMS = 0;                        // 왼쪽 패들의 남은 강화 시간
    int rightBoostMS = 0;                       // 오른쪽 패들의 남은 강화 시간
    int spawnMS = 0;                            // 아이템이 나온 뒤 흐른 시간
    int spawnDelay = 2000;                      // 첫 아이템은 랠리 시작 2초 뒤에 나온다.
    bool alternate = false;                     // 다음 아이템의 높이를 번갈아 바꾼다.


    // 시간 측정: 선생님의 Clock, lastTime, deltaTime 방식
    Clock clock;
    Time lastTime = clock.getElapsedTime();

    while (window.isOpen()) {
        Event event;                            // 창의 X 버튼 입력을 받는다.
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) {
                window.close();
            }
        }

        if (!window.isOpen()) break;            // 닫힌 창에는 더 그리지 않는다.

        Time currentTime = clock.getElapsedTime();
        Time deltaTime = currentTime - lastTime;
        int deltaMS = deltaTime.asMilliseconds(); // 지난 시간을 밀리초로 바꾼다.

        if (deltaMS > 9) {                       // 약 10밀리초마다 갱신한다.
            lastTime = currentTime;
            if (deltaMS > 20) deltaMS = 20;     // 잠깐 멈춘 뒤 공이 한꺼번에 멀리 가지 않게 한다.


            // 1. 패들 이동과 서브
            if (!gameOver) {
                MovePaddle(leftPaddle, deltaMS, Keyboard::W, Keyboard::S);
                MovePaddle(rightPaddle, deltaMS, Keyboard::Up, Keyboard::Down);
            }

            bool spaceDown = Keyboard::isKeyPressed(Keyboard::Space);

            if (spaceDown && !spaceWasDown && !playing && !gameOver) {
                ball.setVelocity(Vector2f(serveDirection * 0.35f, 0.15f));
                playing = true;                 // Space를 한 번 누르면 랠리를 시작한다.
            }

            spaceWasDown = spaceDown;            // 이번 키 상태를 다음 검사에 사용한다.


            // 2. 공 이동과 충돌
            if (playing) {
                float oldX = ball.getCenter().x; // 이동 전 공의 위치를 기억한다.
                world.UpdatePhysics(deltaMS);    // 공을 움직이고 벽·장애물 충돌을 계산한다.

                HitPaddle(ball, leftPaddle, oldX, 1, popSound);   // 왼쪽 패들은 오른쪽으로 받아친다.
                HitPaddle(ball, rightPaddle, oldX, -1, popSound); // 오른쪽 패들은 왼쪽으로 받아친다.


                // 3. 아이템 두 개 생성
                spawnMS = spawnMS + deltaMS;

                if (spawnMS >= spawnDelay) {
                    spawnMS = 0;
                    spawnDelay = 9000;           // 첫 생성 이후에는 9초마다 한 쌍이 나온다.

                    if (alternate) {
                        leftItem.setCenter(Vector2f(360, 200));
                        rightItem.setCenter(Vector2f(440, 400));
                    }
                    else {
                        leftItem.setCenter(Vector2f(360, 400));
                        rightItem.setCenter(Vector2f(440, 200));
                    }

                    alternate = !alternate;     // 다음번에는 두 높이를 바꾼다.
                    leftActive = true;          // 두 아이템을 동시에 나타나게 한다.
                    rightActive = true;
                }

                UpdateItem(leftItem, leftPaddle, leftActive, leftBoostMS,
                    -1, deltaMS, popSound); // 왼쪽 아이템은 왼쪽으로 이동한다.

                UpdateItem(rightItem, rightPaddle, rightActive, rightBoostMS,
                    1, deltaMS, popSound);  // 오른쪽 아이템은 오른쪽으로 이동한다.


                // 4. 득점과 경기 종료
                float x = ball.getCenter().x;

                if (x < -6 || x > 806) {         // 너비 12인 공이 화면을 완전히 벗어났다.
                    if (x < 0) {
                        rightScore = rightScore + 1; // 왼쪽이 놓치면 오른쪽 득점
                        serveDirection = -1;
                    }
                    else {
                        leftScore = leftScore + 1;   // 오른쪽이 놓치면 왼쪽 득점
                        serveDirection = 1;
                    }

                    popSound.play();             // 득점 효과음
                    playing = false;             // 랠리를 끝낸다.
                    ball.setVelocity(Vector2f(0, 0));
                    ball.setCenter(Vector2f(400, 210));

                    if (leftScore == 11 || rightScore == 11) {
                        gameOver = true;         // 먼저 11점을 얻으면 경기가 끝난다.
                    }
                }
            }


            // 5. 화면 그리기
            window.clear();                      // 검은 배경으로 이전 화면을 지운다.
            window.draw(topWall);
            window.draw(bottomWall);
            window.draw(obstacle);
            window.draw(leftPaddle);
            window.draw(rightPaddle);

            if (!gameOver) window.draw(ball);    // 경기가 끝나기 전까지 공을 그린다.
            if (leftActive) window.draw(leftItem);
            if (rightActive) window.draw(rightItem);

            string scoreText = to_string(leftScore) + "  /  " + to_string(rightScore);
            DrawText(window, font, scoreText, 345, 10);        // 위쪽에 점수를 표시한다.
            DrawText(window, font, "P1: W / S", 25, 545);     // 왼쪽 조작 키
            DrawText(window, font, "P2: Up / Down", 555, 545); // 오른쪽 조작 키

            if (gameOver && leftScore == 11) {
                DrawText(window, font, "Player 1 wins!", 300, 380);
            }
            else if (gameOver) {
                DrawText(window, font, "Player 2 wins!", 300, 380);
            }
            else if (!playing) {
                DrawText(window, font, "Press Space to serve", 255, 380);
            }

            window.display();                    // 완성된 화면을 보여 준다.
        }
    }

    return 0;                                    // 프로그램 정상 종료
}