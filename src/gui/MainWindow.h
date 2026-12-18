#ifndef KINGS_LETTER_MAIN_WINDOW_H
#define KINGS_LETTER_MAIN_WINDOW_H

#include "IPlayableRole.h"
#include "Scene.h"
#include "World.h"

#include <QMainWindow>

#include <cstddef>
#include <memory>
#include <string>

class QLabel;
class QGridLayout;
class QGraphicsView;
class QPushButton;
class QStackedWidget;
class QVBoxLayout;
class QWidget;

class MainWindow : public QMainWindow {
public:
    MainWindow();

private:
    World world_;
    SceneBook book_;
    std::unique_ptr<IPlayableRole> role_;
    Scene currentScene_;
    std::string returnSceneId_;
    int currentIteration_;
    QStackedWidget* screens_;
    QWidget* mainMenu_;
    QWidget* chapterMap_;
    QWidget* backstoryPage_;
    QWidget* gameScreen_;
    QWidget* castleScreen_;
    QWidget* endingScreen_;
    QGraphicsView* chapterTree_;
    QLabel* progressLabel_;
    QPushButton* playButton_;
    QLabel* sceneTitle_;
    QLabel* sceneArt_;
    QLabel* locationMapLabel_;
    QLabel* sceneText_;
    QLabel* inventoryLabel_;
    QLabel* endingTitle_;
    QLabel* endingArt_;
    QLabel* endingText_;
    QLabel* castleTitle_;
    QLabel* castleText_;
    QLabel* castleStatus_;
    QLabel* castleLocationMapLabel_;
    QGridLayout* castleActionLayout_;
    QVBoxLayout* actionLayout_;

    QWidget* createMainMenu();
    QWidget* createChapterMap();
    QWidget* createBackstoryPage();
    void rebuildChapterTree();
    QWidget* createGameScreen();
    QWidget* createCastleScreen();
    void startIteration(int iteration);
    void advanceToScene(const std::string& sceneId);
    void renderScene(const Scene& scene);
    void selectAction(std::size_t actionIndex);
    void finishEnding(const std::string& endingId);
    void enterCastleExplore(const std::string& nextSceneId);
    void showCastleRoom(const std::string& roomId);
    void inspectCastleObject(const std::string& objectId);
    void showAfterCallChoices();
    void clearCastleActions();
    void returnFromCastle();
    void returnToMenu();
    void updateInventory();
    void refreshProgress();
};

#endif
