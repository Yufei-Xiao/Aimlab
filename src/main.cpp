#include <iostream>
#include<SFML/Graphics.hpp>
#include"Target.h"
#include "Background.h"
#include<vector>
#include<cstdlib>
using namespace std;
void setText(sf::Text &text, float x, float y){
    sf::FloatRect textRect = text.getLocalBounds();
    text.setOrigin({textRect.position.x + textRect.size.x/2.0f,
    textRect.position.y + textRect.size.y/2.0f});
    text.setPosition(sf::Vector2f(x, y));
}
void setButton(sf::RectangleShape &button,float x,float y) {
    sf::FloatRect textRect = button.getLocalBounds();
    button.setOrigin({textRect.position.x + textRect.size.x/2.0f,
    textRect.position.y + textRect.size.y/2.0f});
    button.setPosition(sf::Vector2f(x, y));
}
enum class GameState {
    Menu,
    Training,
    GameOver,
    Exit
};
GameState runMenu(sf::RenderWindow& welcomewindow,int& points,float& countdown,float& totaltime) {
    sf::Vector2u size = welcomewindow.getSize();

    unsigned int width  = size.x;
    unsigned int height = size.y;

    points=0;
    countdown = totaltime;
    sf::Font font;
    font.openFromFile("fonts/font.ttf");
    sf::Text text1(font);
    text1.setString("Welcome to Aimlab");
    text1.setFillColor(sf::Color::Black);
    text1.setCharacterSize(36);
    text1.setStyle(sf::Text::Bold);
    setText(text1, width/2, height/4);
    sf::Text text2(font);
    text2.setString("Start training");
    text2.setFillColor(sf::Color::Black);
    text2.setCharacterSize(30);

    setText(text2, width/2, height/2);
    sf::Text text3(font);
    text3.setString("When you are in the training, press esc to exit");
    text3.setFillColor(sf::Color::Black);
    text3.setCharacterSize(20);

    setText(text3, width/2, height/3);
    sf::Text text4(font);
    text4.setString("Exit");
    text4.setFillColor(sf::Color::Black);

    setText(text4, width/2, height*3/4);

    sf::RectangleShape button(sf::Vector2f(300, 60));
    button.setFillColor(sf::Color(100, 100, 250));   // blue-ish
    setButton(button, width/2, height/2);
    sf::RectangleShape leavegamebutton(sf::Vector2f(300, 60));
    leavegamebutton.setFillColor(sf::Color(100, 100, 250));   // blue-ish
    setButton(leavegamebutton, width/2, height*3/4);
    while (welcomewindow.isOpen()) {
        while (const optional event=welcomewindow.pollEvent()) {
            if (event->is<sf::Event::Closed>()) {
                welcomewindow.close();

            }
            if (const auto* mouseEvent=event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseEvent->button==sf::Mouse::Button::Left) {


                    if (button.getGlobalBounds().contains({float(mouseEvent->position.x), float(mouseEvent->position.y)})) {
                        return GameState::Training;

                    }
                    if (leavegamebutton.getGlobalBounds().contains({float(mouseEvent->position.x), float(mouseEvent->position.y)})) {
                        return GameState::Exit;
                    }
                }

            }
        }
        welcomewindow.clear(sf::Color(255,255,255));
        welcomewindow.draw(text1);
        welcomewindow.draw(text3);
        welcomewindow.draw(button);
        welcomewindow.draw(leavegamebutton);
        welcomewindow.draw(text2);
        welcomewindow.draw(text4);
        welcomewindow.display();
    }
}
GameState runGame(sf::RenderWindow& window,int& points,float& countdown,float& totaltime) {
    sf::Vector2u size = window.getSize();

    unsigned int width  = size.x;
    unsigned int height = size.y;

    countdown+=3.f;
    sf::Font font;
    font.openFromFile("fonts/font.ttf");
    window.setFramerateLimit(60);
    window.setMouseCursorVisible(false);
    Background background(width,height);
    TargetManager targetManager(width, height);
    // Spawn 3 initial targets
    targetManager.spawnTargets(3);

    sf::RectangleShape topBar(sf::Vector2f(window.getSize().x, 50.f));
    topBar.setFillColor(sf::Color(40, 40, 40)); // dark gray
    topBar.setPosition({0.f, 0.f});
    sf::Text timeText(font);
    timeText.setCharacterSize(24);
    timeText.setFillColor(sf::Color::White);
    timeText.setPosition({20.f, 10.f}); // left side
    sf::Text ptsText(font);

    ptsText.setCharacterSize(24);
    ptsText.setFillColor(sf::Color::White);
    ptsText.setPosition({window.getSize().x - 150.f, 10.f}); // right side



    sf::Clock clock;
    sf::Clock inputLockClock;
    bool mouseLocked = true;   // start with mouse disabled
    float mousecountdown=3.0f;
    sf::Text mouseText(font);
    mouseText.setCharacterSize(32);
    mouseText.setFillColor(sf::Color::White);


    while (window.isOpen()) {
        if (mouseLocked && mousecountdown <0.f) {
            mouseLocked=false;   // unlock mouse input
        }
        while (const optional event=window.pollEvent()) {
            if (const auto* keyEvent=event->getIf<sf::Event::KeyPressed>()) {
                if (keyEvent->scancode==sf::Keyboard::Scancode::Escape) {
                    return GameState::GameOver;
                }
            }
            if (const auto* mouseEvent=event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseEvent->button==sf::Mouse::Button::Left) {
                    sf::Vector2i mousePos=sf::Mouse::getPosition(window);
                    bool hit = targetManager.checkHit(
                        background.cameraYaw,
                        background.cameraPitch
                    );

                    if (hit) {
                        points+=10;
                    }
                    // In your game loop, add:

                }
            }
        }
        if (mouseLocked) {
            float dt1=inputLockClock.restart().asSeconds();
            mousecountdown-=dt1;
            timeText.setString("Time: " + to_string(static_cast<int>(totaltime))+" seconds left");
        }
        if (!mouseLocked) {
            float dt = clock.restart().asSeconds();
            countdown -= dt;
            timeText.setString("Time: " + to_string(static_cast<int>(countdown))+" seconds left");
            if (countdown < 0.f) {
                countdown = 0.f;
                return GameState::GameOver;
            }
        }

        ptsText.setString("PTS: " + to_string(points));
        mouseText.setString("Wait for " + to_string(static_cast<int>(mousecountdown))+" seconds to start!");
        setText(mouseText, width/2, height/4);
        if (!mouseLocked) {
            sf::Vector2i mousePos = sf::Mouse::getPosition(window);
            background.updateCamera(mousePos.x,mousePos.y);
        }
        window.clear();
        background.draw(window);
        window.draw(topBar);
        window.draw(timeText);
        window.draw(ptsText);
        if (mouseLocked) {
            window.draw(mouseText);
        }
        targetManager.draw(window,background.cameraYaw,background.cameraPitch);
        window.display();
    }
}
GameState runGameOver(sf::RenderWindow& window,int& points,float& countdown,float& totaltime) {
    sf::Vector2u size = window.getSize();

    unsigned int width  = size.x;
    unsigned int height = size.y;

    window.setMouseCursorVisible(true);
    sf::Font font;
    font.openFromFile("fonts/font.ttf");
    sf::Text replayText(font);
    sf::Text exitText(font);
    replayText.setString("Replay");
    exitText.setString("Exit");
    replayText.setFillColor(sf::Color::White);
    exitText.setFillColor(sf::Color::White);
    replayText.setCharacterSize(24);
    exitText.setCharacterSize(24);
    setText(replayText,width/2,height/2);
    setText(exitText,width/2,height*3/4);
    sf::RectangleShape replaybutton(sf::Vector2f(300, 60));
    replaybutton.setFillColor(sf::Color(100, 100, 250));
    setButton(replaybutton,width/2,height/2);
    sf::RectangleShape exitbutton(sf::Vector2f(300, 60));
    exitbutton.setFillColor(sf::Color(100, 100, 250));
    setButton(exitbutton,width/2,height*3/4);
    sf::Text EndText(font);
    EndText.setFillColor(sf::Color::Black);
    EndText.setCharacterSize(24);
    EndText.setString("Good Job! You hit "+to_string(static_cast<int>(points/10))+" targets in "+to_string(static_cast<int>(totaltime-countdown))+" seconds!");
    setText(EndText,width/2,height/3);
    while (window.isOpen()) {
        while (const optional event=window.pollEvent()) {
            if (const auto* mouseEvent=event->getIf<sf::Event::MouseButtonPressed>()) {
                if (mouseEvent->button==sf::Mouse::Button::Left) {
                    if (exitbutton.getGlobalBounds().contains({float(mouseEvent->position.x), float(mouseEvent->position.y)})) {
                        return GameState::Exit;
                    }
                    if (replaybutton.getGlobalBounds().contains({float(mouseEvent->position.x), float(mouseEvent->position.y)})) {
                        return GameState::Menu;
                    }
                }

            }
        }

        window.clear(sf::Color(255,255,255));
        window.draw(replaybutton);
        window.draw(exitbutton);
        window.draw(replayText);
        window.draw(exitText);
        window.draw(EndText);
        window.display();
    }


}
int main() {
    sf::RenderWindow window(sf::VideoMode::getDesktopMode(), "Aimlab",sf::Style::None);
    GameState state = GameState::Menu;
    float countdown = 30.f;
    float totalTime = 30.f;
    int points = 0;
    while (window.isOpen()) {
        switch (state) {
            case GameState::Menu:
                state = runMenu(window,points,countdown,totalTime);
                break;
            case GameState::Training:
                state = runGame(window,points,countdown,totalTime);
                break;
            case GameState::GameOver:
                state = runGameOver(window,points,countdown,totalTime);
                break;
            case GameState::Exit:
                window.close();
                break;
        }
    }
    return 0;
}