#include <iostream>           // Print messages to the console.
#include <SFML/Graphics.hpp>  // Use the game window, shapes, text, and keyboard.
#include <SFPhysics.h>        // Handle ball movement and collisions.
#include <vector>             // Store the sound samples in a vector.
#include <SFML/Audio.hpp>     // Play sound effects.

using namespace std;
using namespace sf;
using namespace sfp;

const float KB_SPEED = 0.35f; // Distance a paddle moves in one millisecond
const int TOP = 70;           // Top edge of the court
const int BOTTOM = 530;       // Bottom edge of the court
const int NORMAL = 80;        // Normal paddle length
const int LONG = 140;         // Paddle length after collecting a power-up


// Set the size and center position of a rectangle.
void SetBox(PhysicsRectangle& box, float width, float height, float x, float y) {
    box.setSize(Vector2f(width, height)); // Set the width and height.
    box.setCenter(Vector2f(x, y));        // Move the center to (x, y).
}


// Move a paddle the same way MoveCrossbow() works in the class example.
void MovePaddle(PhysicsRectangle& paddle, int elapsedMS,
    Keyboard::Key upKey, Keyboard::Key downKey) {
    Vector2f pos = paddle.getCenter();    // Read the current paddle position.

    if (Keyboard::isKeyPressed(upKey)) {
        pos.y = pos.y - KB_SPEED * elapsedMS; // Move up.
    }
    if (Keyboard::isKeyPressed(downKey)) {
        pos.y = pos.y + KB_SPEED * elapsedMS; // Move down.
    }
    float half = paddle.getSize().y / 2;  // Distance from the center to either end of the paddle

    if (pos.y - half < TOP) {
        pos.y = TOP + half;               // Keep the paddle below the top wall.
    }
    if (pos.y + half > BOTTOM) {
        pos.y = BOTTOM - half;            // Keep the paddle above the bottom wall.
    }
    paddle.setCenter(pos);                // Apply the new position.
}


// Return the ball at an angle based on where it hits the paddle.
void HitPaddle(PhysicsRectangle& ball, PhysicsRectangle& paddle,
    float oldX, int direction, Sound& hitSound) {
    Vector2f ballPos = ball.getCenter();       // Current ball position
    Vector2f paddlePos = paddle.getCenter();   // Current paddle position
    float half = paddle.getSize().y / 2;       // Half the paddle length
    bool crossed = false;                      // Track whether the ball reached the front of the paddle.

    // This collision check uses a horizontal distance of 12 pixels between centers.
    float face = paddlePos.x + direction * 12;

    if (direction == 1 && oldX >= face && ballPos.x <= face) {
        crossed = true;                        // The ball reached the left paddle's contact line.
    }
    if (direction == -1 && oldX <= face && ballPos.x >= face) {
        crossed = true;                        // The ball reached the right paddle's contact line.
    }
    float difference = ballPos.y - paddlePos.y; // Vertical distance from the paddle center to the ball center

    if (crossed && difference >= -half - 6 && difference <= half + 6) {
        float offset = difference / half;      // Zero at the center, negative above, and positive below.

        if (offset < -1) offset = -1;          // Limit the bounce angle at the top end.
        if (offset > 1) offset = 1;            // Limit the bounce angle at the bottom end.

        ball.setCenter(Vector2f(face, ballPos.y)); // Place the ball in front of the paddle.
        ball.setVelocity(Vector2f(direction * 0.35f, offset * 0.35f)); // Set the return angle from the hit position.
        hitSound.play();                       // Play the sound when the ball hits the paddle.
    }
}
// Move one power-up, check whether it was collected, and update its five-second timer.
void UpdateItem(PhysicsRectangle& item, PhysicsRectangle& paddle,
    bool& active, int& boostMS, int direction,
    int elapsedMS, Sound& hitSound) {
    if (boostMS > 0) {
        boostMS = boostMS - elapsedMS;          // Subtract the elapsed time from the remaining boost time.

        if (boostMS <= 0) {
            boostMS = 0;
            paddle.setSize(Vector2f(12, NORMAL)); // Restore the normal paddle length after five seconds.
        }
    }
    if (active) {
        Vector2f pos = item.getCenter();        // Read the item's position.
        pos.x = pos.x + direction * 0.08f * elapsedMS; // Move the item toward its player's paddle.
        item.setCenter(pos);                    // Apply the new position.

        Vector2f paddlePos = paddle.getCenter();
        float half = paddle.getSize().y / 2;

        // Allow 8 pixels for the item and 6 for the paddle when checking horizontal contact.
        bool touchX = pos.x >= paddlePos.x - 14 && pos.x <= paddlePos.x + 14;
        bool touchY = pos.y >= paddlePos.y - half - 8 && pos.y <= paddlePos.y + half + 8;

        if (touchX && touchY) {
            active = false;                     // Hide the collected item.
            boostMS = 5000;                     // Set the boost timer to five seconds.
            paddle.setSize(Vector2f(12, LONG));  // Make the paddle longer.

            if (paddlePos.y < TOP + LONG / 2) {
                paddlePos.y = TOP + LONG / 2;    // Keep the top of the longer paddle inside the court.
            }

            if (paddlePos.y > BOTTOM - LONG / 2) {
                paddlePos.y = BOTTOM - LONG / 2; // Keep the bottom of the longer paddle inside the court.
            }

            paddle.setCenter(paddlePos);
            hitSound.play();                    // Play the pickup sound.
        }

        if (pos.x < -8 || pos.x > 808) {
            active = false;                     // Hide a missed item after it leaves the screen.
        }
    }
}

// Use the same steps as the class example's scoreText to draw any message.
void DrawText(RenderWindow& window, Font& font, string words, float x, float y) {
    Text text;                                  // Create a text object.
    text.setString(words);                      // Set the message to display.
    text.setFont(font);                         // Set the font.
    text.setPosition(Vector2f(x, y));           // Set the text position.
    window.draw(text);                          // Draw the text in the window.
}

int main() {
    RenderWindow window(VideoMode(800, 600), "Pong"); // Open an 800-by-600 game window.
    World world(Vector2f(0, 0));                      // Create a physics world with no gravity.

    int leftScore = 0;                          // Left player's score
    int rightScore = 0;                         // Right player's score
    bool playing = false;                       // Wait for the first serve.
    bool gameOver = false;                      // The match starts with no winner.
    bool spaceWasDown = false;                  // Prevent repeated serves while Space is held down.
    int serveDirection = 1;                     // Send the first serve to the right.

    const int sampleRate = 22050;            // Number of sound samples per second
    const int count = sampleRate / 10;       // Number of samples for one tenth of a second
    vector<Int16> samples(count);            // Storage for the sound samples

    for (int i = 0; i < count; i++) {
        if ((i / 25) % 2 == 0) {
            samples[i] = 3000;               // Use a positive value for 25 samples.
        }
        else {
            samples[i] = -3000;              // Use a negative value for the next 25 samples.
        }
    }

    SoundBuffer popBuffer;
    popBuffer.loadFromSamples(samples.data(), count, 1, sampleRate); // Create a beep from the samples.

    Sound popSound;
    popSound.setBuffer(popBuffer);           // Attach the beep to the sound object for playback.

    // Font
    Font font;
    if (!font.loadFromFile("arial.ttf")) {       // Look for the font in the project first.
        if (!font.loadFromFile("C:/Windows/Fonts/arial.ttf")) {
            cout << "Could not load Arial." << endl;
            return 1;                           // Exit if the font cannot be found in either location.
        }
    }

    // Paddles
    PhysicsRectangle leftPaddle;
    SetBox(leftPaddle, 12, NORMAL, 40, 300);     // Position the left paddle.

    PhysicsRectangle rightPaddle;
    SetBox(rightPaddle, 12, NORMAL, 760, 300);   // Position the right paddle.


    // Top and bottom walls
    PhysicsRectangle topWall;
    SetBox(topWall, 800, 4, 400, TOP - 2);
    topWall.setStatic(true);                    // Keep the wall in place when the ball hits it.
    world.AddPhysicsBody(topWall);              // Add the wall to the physics world.

    PhysicsRectangle bottomWall;
    SetBox(bottomWall, 800, 4, 400, BOTTOM + 2);
    bottomWall.setStatic(true);
    world.AddPhysicsBody(bottomWall);

    // Additional feature 1: center obstacle
    PhysicsRectangle obstacle;
    SetBox(obstacle, 50, 50, 400, 300);          // Place a square in the center of the court.
    obstacle.setStatic(true);                   // Keep the obstacle in place.
    world.AddPhysicsBody(obstacle);             // Let the ball bounce off the obstacle.

    // Ball
    PhysicsRectangle ball;
    SetBox(ball, 10, 10, 400, 210);             // Start each serve above the obstacle.
    ball.setVelocity(Vector2f(0, 0));           // Keep the ball still until the serve.
    world.AddPhysicsBody(ball);

    // Play a sound on collision, as in the class example's balloon.onCollision handler.
    ball.onCollision = [&topWall, &bottomWall, &obstacle, &popSound]
    (PhysicsBodyCollisionResult result) {
        if (result.object2 == topWall ||
            result.object2 == bottomWall ||
            result.object2 == obstacle) {
            popSound.play();
        }
        };

    // Additional feature 2: paddle power-ups that move toward opposite sides
    PhysicsRectangle leftItem;
    SetBox(leftItem, 15, 15, 360, 200);

    PhysicsRectangle rightItem;
    SetBox(rightItem, 15, 15, 440, 400);

    bool leftActive = false;                    // Hide the left item at the start.
    bool rightActive = false;                   // Hide the right item at the start.
    int leftBoostMS = 0;                        // Remaining boost time for the left paddle
    int rightBoostMS = 0;                       // Remaining boost time for the right paddle
    int spawnMS = 0;                            // Rally time accumulated toward the next pair of items
    int spawnDelay = 2000;                      // Spawn the first pair after two seconds of play.
    bool alternate = false;                     // Alternate the item heights with each new pair.

    // Track elapsed time using Clock, lastTime, and deltaTime as in the class example.
    Clock clock;
    Time lastTime = clock.getElapsedTime();

    while (window.isOpen()) {
        Event event;                            // Store window events, including a click on the close button.
        while (window.pollEvent(event)) {
            if (event.type == Event::Closed) {
                window.close();
            }
        }

        if (!window.isOpen()) break;            // Stop before drawing to a closed window.

        Time currentTime = clock.getElapsedTime();
        Time deltaTime = currentTime - lastTime;
        int deltaMS = deltaTime.asMilliseconds(); // Convert the elapsed time to milliseconds.

        if (deltaMS > 9) {                       // Update after at least 10 milliseconds have passed.
            lastTime = currentTime;
            if (deltaMS > 20) deltaMS = 20;     // Keep the ball from jumping too far after a delay.

            //Move the paddles and serve.
            if (!gameOver) {
                MovePaddle(leftPaddle, deltaMS, Keyboard::W, Keyboard::S);
                MovePaddle(rightPaddle, deltaMS, Keyboard::Up, Keyboard::Down);
            }

            bool spaceDown = Keyboard::isKeyPressed(Keyboard::Space);

            if (spaceDown && !spaceWasDown && !playing && !gameOver) {
                ball.setVelocity(Vector2f(serveDirection * 0.35f, 0.15f));
                playing = true;                 // Start the rally with one press of Space.
            }

            spaceWasDown = spaceDown;            // Remember the key state for the next update.

            //Move the ball and handle collisions.
            if (playing) {
                float oldX = ball.getCenter().x; // Save the ball's horizontal position before it moves.
                world.UpdatePhysics(deltaMS);    // Move the ball and handle wall and obstacle collisions.

                HitPaddle(ball, leftPaddle, oldX, 1, popSound);   // The left paddle returns the ball to the right.
                HitPaddle(ball, rightPaddle, oldX, -1, popSound); // The right paddle returns the ball to the left.

                //Spawn a pair of items.
                spawnMS = spawnMS + deltaMS;

                if (spawnMS >= spawnDelay) {
                    spawnMS = 0;
                    spawnDelay = 9000;           // After the first pair, spawn a new pair every nine seconds of play.

                    if (alternate) {
                        leftItem.setCenter(Vector2f(360, 200));
                        rightItem.setCenter(Vector2f(440, 400));
                    }
                    else {
                        leftItem.setCenter(Vector2f(360, 400));
                        rightItem.setCenter(Vector2f(440, 200));
                    }

                    alternate = !alternate;     // Swap the two heights for the next pair.
                    leftActive = true;          // Make both items appear at the same time.
                    rightActive = true;
                }

                UpdateItem(leftItem, leftPaddle, leftActive, leftBoostMS,
                    -1, deltaMS, popSound); // Move the left item toward the left paddle.

                UpdateItem(rightItem, rightPaddle, rightActive, rightBoostMS,
                    1, deltaMS, popSound);  // Move the right item toward the right paddle.


                //Update the score and check for the end of the match.
                float x = ball.getCenter().x;

                if (x < -6 || x > 806) {         // Count a point once the ball is fully outside the window.
                    if (x < 0) {
                        rightScore = rightScore + 1; // The right player scores when the left player misses.
                        serveDirection = -1;
                    }
                    else {
                        leftScore = leftScore + 1;   // The left player scores when the right player misses.
                        serveDirection = 1;
                    }

                    popSound.play();             // Play the scoring sound.
                    playing = false;             // End the rally.
                    ball.setVelocity(Vector2f(0, 0));
                    ball.setCenter(Vector2f(400, 210));

                    if (leftScore == 11 || rightScore == 11) {
                        gameOver = true;         // The first player to reach 11 points wins.
                    }
                }
            }

            //Draw the game screen.
            window.clear();                      // Clear the previous frame with a black background.
            window.draw(topWall);
            window.draw(bottomWall);
            window.draw(obstacle);
            window.draw(leftPaddle);
            window.draw(rightPaddle);

            if (!gameOver) window.draw(ball);    // Draw the ball until the match ends.
            if (leftActive) window.draw(leftItem);
            if (rightActive) window.draw(rightItem);

            string scoreText = to_string(leftScore) + "  /  " + to_string(rightScore);
            DrawText(window, font, scoreText, 345, 10);        // Display the score at the top.
            DrawText(window, font, "P1: W / S", 25, 545);     // Show the left player's controls.
            DrawText(window, font, "P2: Up / Down", 555, 545); // Show the right player's controls.

            if (gameOver && leftScore == 11) {
                DrawText(window, font, "Player 1 wins!", 300, 380);
            }
            else if (gameOver) {
                DrawText(window, font, "Player 2 wins!", 300, 380);
            }
            else if (!playing) {
                DrawText(window, font, "Press Space to serve", 255, 380);
            }

            window.display();                    // Show the completed frame.
        }
    }

    return 0;                                    // Exit the program normally.
}