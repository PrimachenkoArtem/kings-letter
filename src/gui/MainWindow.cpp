#include "MainWindow.h"

#include "Hero.h"
#include "PathUtil.h"
#include "Villain.h"

#include <QFontDatabase>
#include <QFrame>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QBrush>
#include <QColor>
#include <QLabel>
#include <QLayoutItem>
#include <QMessageBox>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QTreeWidget>
#include <QVBoxLayout>
#include <QWidget>

#include <utility>
#include <vector>

namespace {

const char* kChapterTitles[] = {
    "Герой и письмо",
    "Колдун",
    "Кузница",
    "Осмотр замка",
    "Герой у ворот",
    "Выбор колдуна",
    "Последняя встреча"
};

const char* kRoomIds[] = {"basement", "alchemy", "library", "office"};
const char* kRoomTitles[] = {"Подвал", "Алхимическая", "Библиотека", "Кабинет"};

struct PlotEnding {
    const char* id;
    const char* title;
};

const PlotEnding kPlotEndings[][4] = {
    {{"sleep", "Сон"}, {"strangle", "Удушение"}, {"no_chance", "Без шанса"}},
    {{"wizard_win", "Победа колдуна"}, {"wizard_lose", "Поражение"}, {"wizard_surrender", "Сдался"}},
    {{"burned", "Сожжён"}, {"honest_fight", "Честный бой"}, {"slain_melee", "Убит в рукопашной"}},
    {{"orc_bodyguards", "Орки-стражи"}, {"no_preparation", "Без подготовки"},
     {"paranoia", "Паранойя"}, {"too_confident", "Самоуверенность"}},
    {{"window_victory", "Победа через окно"}, {"exhausted", "Изнеможение"},
     {"frog_defeat", "Орки у ворот"}},
    {{"ending_stay", "Остаться в замке"}, {"ending_battle", "Идти в бой"}},
    {{"ending_victory", "Победа в бою"}, {"ending_friendship", "Дружба с колдуном"},
     {"ending_dungeon", "Подвал"}, {"ending_defeat", "Поражение в бою"}}
};

const int kPlotEndingCounts[] = {3, 3, 3, 4, 3, 2, 4};

QString fromUtf8(const std::string& value) {
    return QString::fromUtf8(value.data(), static_cast<int>(value.size()));
}

QLabel* makeLabel(const QString& text, const QString& styleClass = QString()) {
    QLabel* label = new QLabel(text);
    label->setWordWrap(true);
    if (!styleClass.isEmpty()) {
        label->setProperty("class", styleClass);
    }
    return label;
}

QPushButton* makeButton(const QString& text, const QString& styleClass = QString()) {
    QPushButton* button = new QPushButton(text);
    if (!styleClass.isEmpty()) {
        button->setProperty("class", styleClass);
    }
    return button;
}

}  // namespace

MainWindow::MainWindow()
    : screens_(new QStackedWidget)
    , mainMenu_(nullptr)
    , chapterMap_(nullptr)
    , gameScreen_(nullptr)
    , castleScreen_(nullptr)
    , chapterTree_(nullptr)
    , progressLabel_(nullptr)
    , sceneContextLabel_(nullptr)
    , sceneTitle_(nullptr)
    , sceneArt_(nullptr)
    , locationMapLabel_(nullptr)
    , sceneText_(nullptr)
    , inventoryLabel_(nullptr)
    , endingTitle_(nullptr)
    , endingText_(nullptr)
    , castleTitle_(nullptr)
    , castleText_(nullptr)
    , castleStatus_(nullptr)
    , castleActionLayout_(nullptr)
    , actionLayout_(nullptr) {
    setWindowTitle(QStringLiteral("Письмо короля"));
    setMinimumSize(900, 620);
    resize(1100, 720);

    world_.load();
    mainMenu_ = createMainMenu();
    chapterMap_ = createChapterMap();
    gameScreen_ = createGameScreen();
    castleScreen_ = createCastleScreen();
    QWidget* endingScreen = new QWidget;
    QVBoxLayout* endingLayout = new QVBoxLayout(endingScreen);
    endingLayout->setContentsMargins(72, 54, 72, 48);
    endingLayout->setSpacing(18);
    endingTitle_ = makeLabel(QString(), "title");
    endingText_ = makeLabel(QString(), "endingText");
    QPushButton* menuButton = makeButton(QStringLiteral("В главное меню"), "primary");
    menuButton->setMaximumWidth(320);
    endingLayout->addWidget(makeLabel(QStringLiteral("ИСТОРИЯ ЗАВЕРШЕНА"), "eyebrow"));
    endingLayout->addWidget(endingTitle_);
    endingLayout->addWidget(endingText_, 1);
    endingLayout->addWidget(menuButton, 0, Qt::AlignLeft);

    screens_->addWidget(mainMenu_);
    screens_->addWidget(chapterMap_);
    screens_->addWidget(gameScreen_);
    screens_->addWidget(castleScreen_);
    screens_->addWidget(endingScreen);
    setCentralWidget(screens_);
    refreshProgress();
    connect(menuButton, &QPushButton::clicked, this, [this]() { returnToMenu(); });

    setStyleSheet(QStringLiteral(
        "QMainWindow, QWidget { background: #10131b; color: #e8eaf0; "
        "font-family: 'Avenir Next', 'Segoe UI', sans-serif; }"
        "QLabel[class='eyebrow'] { color: #d7a85a; font-size: 13px; "
        "font-weight: 700; letter-spacing: 2px; }"
        "QLabel[class='title'] { color: #f5f0e6; font-size: 34px; "
        "font-weight: 700; }"
        "QLabel[class='subtitle'] { color: #a7adba; font-size: 16px; }"
        "QLabel[class='sectionTitle'] { color: #f5f0e6; font-size: 25px; "
        "font-weight: 700; }"
        "QLabel[class='muted'] { color: #a7adba; font-size: 14px; }"
        "QLabel[class='progress'] { color: #d7a85a; font-size: 14px; "
        "font-weight: 600; }"
        "QLabel[class='art'] { background: #171b24; color: #d7a85a; "
        "border: 1px solid #343b49; border-radius: 10px; padding: 14px; }"
        "QLabel[class='story'] { background: #171b24; color: #e8eaf0; "
        "border-radius: 10px; padding: 18px; font-size: 17px; }"
        "QLabel[class='panelLabel'] { color: #d7a85a; font-size: 12px; "
        "font-weight: 700; letter-spacing: 1px; }"
        "QLabel[class='locationMap'] { background: #171b24; color: #a7adba; "
        "border: 1px solid #343b49; border-radius: 10px; padding: 12px; "
        "font-size: 14px; }"
        "QLabel[class='inventory'] { color: #d7a85a; background: #171b24; "
        "border-radius: 8px; padding: 12px; }"
        "QLabel[class='endingText'] { color: #e8eaf0; font-size: 18px; "
        "background: #171b24; border-radius: 10px; padding: 24px; }"
        "QPushButton { background: #1b202b; border: 1px solid #343b49; "
        "border-radius: 10px; padding: 14px 18px; color: #e8eaf0; "
        "font-size: 15px; text-align: left; }"
        "QPushButton:hover { background: #252c39; border-color: #d7a85a; }"
        "QPushButton[class='primary'] { background: #bd8740; border: 0; "
        "color: #17130e; font-weight: 700; }"
        "QPushButton[class='primary']:hover { background: #d7a85a; }"
        "QPushButton[class='chapter'] { min-height: 84px; font-size: 16px; "
        "font-weight: 600; }"
        "QPushButton[class='chapter']:disabled { color: #697180; "
        "background: #151922; border-color: #252a34; }"
        "QPushButton[class='back'] { background: transparent; border: 0; "
        "color: #c1c6d0; padding-left: 0; }"
    ));
}

QWidget* MainWindow::createMainMenu() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(72, 54, 72, 48);
    layout->setSpacing(18);
    layout->addWidget(makeLabel(QStringLiteral("ТЕКСТОВОЕ ПРИКЛЮЧЕНИЕ"), "eyebrow"));
    layout->addSpacing(30);
    layout->addWidget(makeLabel(QStringLiteral("Письмо короля"), "title"));
    layout->addWidget(makeLabel(
        QStringLiteral("Семь глав. Несколько решений. Ни одна история не заканчивается одинаково."),
        "subtitle"));
    layout->addSpacing(30);

    QPushButton* continueButton = makeButton(QStringLiteral("Продолжить  →"), "primary");
    continueButton->setMaximumWidth(360);
    layout->addWidget(continueButton, 0, Qt::AlignLeft);
    QPushButton* chaptersButton = makeButton(QStringLiteral("Карта глав"));
    chaptersButton->setMaximumWidth(360);
    layout->addWidget(chaptersButton, 0, Qt::AlignLeft);
    layout->addStretch();
    progressLabel_ = makeLabel(QString(), "progress");
    layout->addWidget(progressLabel_);
    layout->addWidget(makeLabel(QStringLiteral("Qt-интерфейс · единое окно"), "muted"));

    connect(continueButton, &QPushButton::clicked, this, [this]() {
        startIteration(world_.unlockedIteration());
    });
    connect(chaptersButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(chapterMap_);
    });
    return page;
}

QWidget* MainWindow::createChapterMap() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(56, 38, 56, 42);
    layout->setSpacing(18);
    QPushButton* backButton = makeButton(QStringLiteral("←  Главное меню"), "back");
    layout->addWidget(backButton, 0, Qt::AlignLeft);
    layout->addWidget(makeLabel(QStringLiteral("Дерево сюжета"), "sectionTitle"));
    layout->addWidget(makeLabel(
        QStringLiteral("Ответвления показывают концовки. Только сюжетные переходы открывают следующую главу."),
        "muted"));

    chapterTree_ = new QTreeWidget;
    chapterTree_->setHeaderHidden(true);
    chapterTree_->setIndentation(24);
    chapterTree_->setAnimated(true);
    chapterTree_->setUniformRowHeights(true);
    chapterTree_->setStyleSheet(QStringLiteral(
        "QTreeWidget { background: #141821; border: 1px solid #343b49; "
        "border-radius: 10px; padding: 10px; font-size: 15px; }"
        "QTreeWidget::item { padding: 5px 2px; }"
        "QTreeWidget::item:selected { background: #34303a; }"));
    layout->addWidget(chapterTree_, 1);
    connect(chapterTree_, &QTreeWidget::itemClicked, this,
            [this](QTreeWidgetItem* item, int) {
                const int iteration = item->data(0, Qt::UserRole).toInt();
                if (iteration > 0 && iteration <= world_.unlockedIteration()) {
                    if (iteration == 7) {
                        world_.setBattlePath(item->data(0, Qt::UserRole + 1).toBool());
                    }
                    startIteration(iteration);
                }
            });
    rebuildChapterTree();

    connect(backButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(mainMenu_);
    });
    return page;
}

void MainWindow::rebuildChapterTree() {
    if (!chapterTree_) {
        return;
    }
    chapterTree_->clear();
    addChapterTreeItem(nullptr, 1, world_.getBattlePath());
    chapterTree_->expandAll();
}

QTreeWidgetItem* MainWindow::addChapterTreeItem(QTreeWidgetItem* parent, int iteration,
                                                bool battlePath) {
    QTreeWidgetItem* chapter = parent ? new QTreeWidgetItem(parent)
                                      : new QTreeWidgetItem(chapterTree_);
    const bool unlocked = iteration <= world_.unlockedIteration();
    const QString state = unlocked ? QStringLiteral("ОТКРЫТА")
                                   : QStringLiteral("ЗАКРЫТА");
    QString pathLabel;
    if (iteration == 7) {
        pathLabel = battlePath ? QStringLiteral(" · БИТВА") : QStringLiteral(" · МИР");
    }
    chapter->setText(0, QStringLiteral("ГЛАВА %1 · %2%3   [%4]")
                            .arg(iteration)
                            .arg(QString::fromUtf8(kChapterTitles[iteration - 1]))
                            .arg(pathLabel)
                            .arg(state));
    chapter->setData(0, Qt::UserRole, iteration);
    chapter->setData(0, Qt::UserRole + 1, battlePath);
    if (!unlocked) {
        chapter->setDisabled(true);
    }
    if (unlocked) {
        chapter->setForeground(0, QBrush(QColor("#f0c878")));
    }

    for (int i = 0; i < kPlotEndingCounts[iteration - 1]; ++i) {
        const PlotEnding& route = kPlotEndings[iteration - 1][i];
        const int nextIteration = World::nextIterationForEnding(route.id);
        const bool opensNext = nextIteration == iteration + 1;
        const bool completed = world_.isEndingCompleted(route.id);
        QString routeText = completed ? QStringLiteral("✓  ") : QStringLiteral("○  ");
        routeText += QString::fromUtf8(route.title);
        if (opensNext) {
            routeText += QStringLiteral("  →  Глава %1").arg(nextIteration);
        } else if (iteration == 7) {
            routeText += QStringLiteral("  ·  финал");
        }

        QTreeWidgetItem* ending = new QTreeWidgetItem(chapter);
        ending->setText(0, routeText);
        ending->setData(0, Qt::UserRole, 0);
        if (opensNext) {
            ending->setForeground(0, QBrush(QColor("#d7a85a")));
        } else {
            ending->setForeground(0, QBrush(QColor("#a7adba")));
        }
        if (completed) {
            ending->setForeground(0, QBrush(QColor("#8fca9b")));
        }
        ending->setToolTip(0, opensNext
                                  ? QStringLiteral("Эта концовка открывает следующую главу.")
                                  : QStringLiteral("Эта концовка не открывает следующую главу."));

        if (opensNext && nextIteration <= 7) {
            const bool nextBattlePath = route.id == std::string("ending_battle")
                                            ? true
                                            : route.id == std::string("ending_stay")
                                                  ? false
                                                  : battlePath;
            addChapterTreeItem(ending, nextIteration, nextBattlePath);
        }
    }
    return chapter;
}

QWidget* MainWindow::createGameScreen() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(40, 28, 40, 32);
    layout->setSpacing(12);

    QHBoxLayout* header = new QHBoxLayout;
    QPushButton* backButton = makeButton(QStringLiteral("←  Выйти в меню"), "back");
    header->addWidget(backButton, 0, Qt::AlignLeft);
    header->addStretch();
    sceneContextLabel_ = makeLabel(QString(), "progress");
    header->addWidget(sceneContextLabel_, 0, Qt::AlignRight);
    layout->addLayout(header);

    sceneTitle_ = makeLabel(QString(), "sectionTitle");
    layout->addWidget(sceneTitle_);

    QWidget* content = new QWidget;
    QHBoxLayout* columns = new QHBoxLayout(content);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(18);

    QWidget* leftPanel = new QWidget;
    QVBoxLayout* leftLayout = new QVBoxLayout(leftPanel);
    leftLayout->setContentsMargins(0, 0, 0, 0);
    leftLayout->setSpacing(10);
    leftLayout->addWidget(makeLabel(QStringLiteral("ИЛЛЮСТРАЦИЯ"), "panelLabel"));
    sceneArt_ = makeLabel(QString(), "art");
    sceneArt_->setTextFormat(Qt::PlainText);
    sceneArt_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    sceneArt_->setAlignment(Qt::AlignTop | Qt::AlignHCenter);
    sceneArt_->setWordWrap(false);
    QScrollArea* artScroll = new QScrollArea;
    artScroll->setWidgetResizable(true);
    artScroll->setFrameShape(QFrame::NoFrame);
    artScroll->setMinimumWidth(280);
    artScroll->setWidget(sceneArt_);
    leftLayout->addWidget(artScroll, 1);
    leftLayout->addWidget(makeLabel(QStringLiteral("МАРШРУТ"), "panelLabel"));
    locationMapLabel_ = makeLabel(QString(), "locationMap");
    locationMapLabel_->setTextFormat(Qt::RichText);
    leftLayout->addWidget(locationMapLabel_);
    leftLayout->addWidget(makeLabel(QStringLiteral("СОСТОЯНИЕ"), "panelLabel"));
    sceneText_ = makeLabel(QString(), "story");
    inventoryLabel_ = makeLabel(QString(), "inventory");
    inventoryLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    leftLayout->addWidget(inventoryLabel_);

    QWidget* rightPanel = new QWidget;
    QVBoxLayout* rightLayout = new QVBoxLayout(rightPanel);
    rightLayout->setContentsMargins(0, 0, 0, 0);
    rightLayout->setSpacing(10);
    rightLayout->addWidget(makeLabel(QStringLiteral("ИСТОРИЯ"), "panelLabel"));
    QScrollArea* storyScroll = new QScrollArea;
    storyScroll->setWidgetResizable(true);
    storyScroll->setFrameShape(QFrame::NoFrame);
    storyScroll->setWidget(sceneText_);
    rightLayout->addWidget(storyScroll, 3);
    rightLayout->addWidget(makeLabel(QStringLiteral("ТВОЙ ВЫБОР"), "panelLabel"));

    QScrollArea* choicesScroll = new QScrollArea;
    choicesScroll->setWidgetResizable(true);
    choicesScroll->setFrameShape(QFrame::NoFrame);
    QWidget* choices = new QWidget;
    actionLayout_ = new QVBoxLayout(choices);
    actionLayout_->setContentsMargins(0, 0, 0, 0);
    actionLayout_->setSpacing(8);
    choicesScroll->setWidget(choices);
    rightLayout->addWidget(choicesScroll, 2);

    columns->addWidget(leftPanel, 4);
    columns->addWidget(rightPanel, 6);
    layout->addWidget(content, 1);

    connect(backButton, &QPushButton::clicked, this, [this]() { returnToMenu(); });
    return page;
}

QWidget* MainWindow::createCastleScreen() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(52, 36, 52, 40);
    layout->setSpacing(16);
    QPushButton* backButton = makeButton(QStringLiteral("←  Вернуться к истории"), "back");
    layout->addWidget(backButton, 0, Qt::AlignLeft);
    layout->addWidget(makeLabel(QStringLiteral("Осмотр замка"), "eyebrow"));

    QGridLayout* rooms = new QGridLayout;
    for (int i = 0; i < 4; ++i) {
        QPushButton* roomButton = makeButton(QString::fromUtf8(kRoomTitles[i]));
        rooms->addWidget(roomButton, 0, i);
        connect(roomButton, &QPushButton::clicked, this, [this, i]() {
            showCastleRoom(kRoomIds[i]);
        });
    }
    layout->addLayout(rooms);
    castleTitle_ = makeLabel(QString(), "sectionTitle");
    castleText_ = makeLabel(QString(), "story");
    castleText_->setMinimumHeight(180);
    castleStatus_ = makeLabel(QString(), "muted");
    layout->addWidget(castleTitle_);
    layout->addWidget(castleText_, 1);
    layout->addWidget(castleStatus_);
    QWidget* actions = new QWidget;
    castleActionLayout_ = new QGridLayout(actions);
    castleActionLayout_->setContentsMargins(0, 0, 0, 0);
    castleActionLayout_->setHorizontalSpacing(10);
    castleActionLayout_->setVerticalSpacing(8);
    layout->addWidget(actions);
    QPushButton* finishButton = makeButton(QStringLiteral("Закончить осмотр →"), "primary");
    QHBoxLayout* controls = new QHBoxLayout;
    controls->addStretch();
    controls->addWidget(finishButton);
    layout->addLayout(controls);

    connect(finishButton, &QPushButton::clicked, this, [this]() { returnFromCastle(); });
    connect(backButton, &QPushButton::clicked, this, [this]() { returnFromCastle(); });
    showCastleRoom("basement");
    return page;
}

void MainWindow::startIteration(int iteration) {
    const bool keepArmor = iteration >= 4 && world_.hasArmor();
    world_.resetPlaythrough();
    if (keepArmor) {
        world_.setHasArmor(true);
    }

    if (iteration <= 1) {
        role_.reset(new Hero(world_, 1));
    } else if (iteration == 2) {
        role_.reset(new Villain(world_));
    } else if (iteration == 3) {
        role_.reset(new Hero(world_, 3));
    } else if (iteration == 4) {
        role_.reset(new Villain(world_, 4));
    } else if (iteration == 5) {
        role_.reset(new Hero(world_, 5));
    } else if (iteration == 6) {
        role_.reset(new Villain(world_, 6));
    } else {
        role_.reset(new Hero(world_, 7));
    }

    if (!book_.loadFromFile(gameDataFile(role_->sceneFile()))) {
        QMessageBox::critical(this, QStringLiteral("Не удалось начать главу"),
                              QStringLiteral("Не удалось загрузить файл сцен:\n%1")
                                  .arg(fromUtf8(role_->sceneFile())));
        returnToMenu();
        return;
    }
    advanceToScene(role_->startSceneId());
}

void MainWindow::advanceToScene(const std::string& sceneId) {
    std::string nextId = sceneId;
    while (!nextId.empty()) {
        const Scene* scene = book_.find(nextId);
        if (!scene) {
            QMessageBox::critical(this, QStringLiteral("Ошибка сценария"),
                                  QStringLiteral("Сцена «%1» не найдена.")
                                      .arg(fromUtf8(nextId)));
            returnToMenu();
            return;
        }

        if (scene->type == "ending_gate") {
            finishEnding(world_.hasSword() ? "no_chance" : "strangle");
            return;
        }
        if (scene->type == "branch_pouch") {
            nextId = world_.hasCoinPouch() ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_armor") {
            if (!world_.hasArmor()) {
                finishEnding(scene->fail_ending);
                return;
            }
            nextId = scene->ok_next;
            continue;
        }
        if (scene->type == "gate_sword") {
            finishEnding(world_.hasSword() ? scene->win_ending : scene->fail_ending);
            return;
        }
        if (scene->type == "gate_orcs") {
            finishEnding(world_.orcsGuarding() ? scene->win_ending : scene->fail_ending);
            return;
        }
        if (scene->type == "gate_books") {
            nextId = world_.libraryBooksRead() >= 3 ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_equipment") {
            if (world_.hasSword() && world_.hasArmor()) {
                nextId = scene->ok_next;
                continue;
            }
            finishEnding(scene->fail_ending);
            return;
        }
        currentScene_ = *scene;
        renderScene(currentScene_);
        screens_->setCurrentWidget(gameScreen_);
        return;
    }

    QMessageBox::critical(this, QStringLiteral("Ошибка сценария"),
                          QStringLiteral("У сцены отсутствует следующий переход."));
    returnToMenu();
}

void MainWindow::renderScene(const Scene& scene) {
    sceneTitle_->setText(scene.title.empty() ? fromUtf8(scene.id) : fromUtf8(scene.title));
    if (role_) {
        sceneContextLabel_->setText(QStringLiteral("%1  ·  %2")
                                        .arg(fromUtf8(role_->getName()),
                                             fromUtf8(role_->getGoal())));
    }
    sceneArt_->setText(fromUtf8(book_.loadAscii(scene.ascii)));
    sceneArt_->setVisible(!scene.ascii.empty());
    const struct {
        const char* id;
        const char* title;
    } route[] = {
        {"home", "Дом"},
        {"field", "Поле"},
        {"forge_trail", "Тропа к кузнице"},
        {"forge", "Кузница"},
        {"gates", "Ворота замка"},
        {"castle", "Замок"},
        {"stairs", "Лестница"},
        {"wizard", "Комната колдуна"}
    };
    const auto locationLine = [&scene](const char* id, const char* title) {
        const QString label = QString::fromUtf8(title);
        if (scene.location == id) {
            return QStringLiteral("<b style='color:#f0c878'>● %1</b>").arg(label);
        }
        return QStringLiteral("○ %1").arg(label);
    };
    QString map = locationLine(route[0].id, route[0].title)
        + QStringLiteral("<br>↓<br>")
        + locationLine(route[1].id, route[1].title);
    const bool forgePathVisible = scene.id == "field_paths"
        || scene.id == "forge_trail" || scene.id == "forge";
    if (forgePathVisible) {
        map += QStringLiteral("<br>&nbsp;&nbsp;└→ ")
            + locationLine(route[2].id, route[2].title)
            + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;└→ ")
            + locationLine(route[3].id, route[3].title);
    }
    map += QStringLiteral("<br>↓<br>")
        + locationLine(route[4].id, route[4].title)
        + QStringLiteral("<br>↓<br>")
        + locationLine(route[5].id, route[5].title)
        + QStringLiteral("<br>↓<br>")
        + locationLine(route[6].id, route[6].title)
        + QStringLiteral("<br>↓<br>")
        + locationLine(route[7].id, route[7].title);
    locationMapLabel_->setText(map);
    locationMapLabel_->setVisible(!scene.location.empty());
    sceneText_->setText(fromUtf8(scene.text));
    updateInventory();

    while (QLayoutItem* item = actionLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (std::size_t i = 0; i < scene.actions.size(); ++i) {
        const QString actionLabel = QStringLiteral("%1   %2")
                                       .arg(static_cast<int>(i + 1))
                                       .arg(fromUtf8(scene.actions[i].label));
        QPushButton* actionButton = makeButton(actionLabel);
        actionLayout_->addWidget(actionButton);
        connect(actionButton, &QPushButton::clicked, this, [this, i]() {
            selectAction(i);
        });
    }
    if (scene.actions.empty()) {
        sceneText_->setText(sceneText_->text()
                            + QStringLiteral("\n\n[В этой сцене нет доступных действий.]"));
    }
}

void MainWindow::selectAction(std::size_t actionIndex) {
    if (actionIndex >= currentScene_.actions.size()) {
        return;
    }
    const SceneAction action = currentScene_.actions[actionIndex];
    if (action.id == "explore_castle") {
        enterCastleExplore(action.next);
        return;
    }

    role_->performAction(action.id);
    if (!action.ending.empty()) {
        finishEnding(action.ending);
        return;
    }
    if (role_->checkWinCondition() || role_->checkLoseCondition()) {
        finishEnding(world_.currentEnding());
        return;
    }
    advanceToScene(action.next);
}

void MainWindow::finishEnding(const std::string& endingId) {
    world_.setCurrentEnding(endingId);
    world_.markEndingCompleted(endingId);
    if (!world_.save()) {
        QMessageBox::warning(this, QStringLiteral("Сохранение не удалось"),
                             QStringLiteral("Концовка достигнута, но прогресс не удалось сохранить."));
    }

    const bool won = role_ && role_->checkWinCondition();
    endingTitle_->setText(won ? QStringLiteral("Успех") : QStringLiteral("Концовка"));
    QString ending = fromUtf8(book_.loadEnding(endingId));
    if (role_) {
        ending += QStringLiteral("\n\n%1 — %2")
                      .arg(fromUtf8(role_->getName()), fromUtf8(role_->getGoal()));
    }
    endingText_->setText(ending);
    refreshProgress();
    screens_->setCurrentWidget(endingText_->parentWidget());
}

void MainWindow::enterCastleExplore(const std::string& nextSceneId) {
    returnSceneId_ = nextSceneId;
    showCastleRoom("basement");
    castleStatus_->setText(world_.orcsGuarding()
                               ? QStringLiteral("Орки уже вызваны.")
                               : QStringLiteral("Выберите комнату для осмотра."));
    screens_->setCurrentWidget(castleScreen_);
}

void MainWindow::showCastleRoom(const std::string& roomId) {
    castleStatus_->setText(QStringLiteral("Выбери предмет, чтобы осмотреть его."));
    const Scene* room = book_.find(roomId);
    if (room) {
        castleTitle_->setText(room->title.empty() ? fromUtf8(roomId) : fromUtf8(room->title));
        castleText_->setText(fromUtf8(room->text));
    } else {
        castleTitle_->setText(fromUtf8(roomId));
        castleText_->setText(QStringLiteral("Здесь пока нет описания."));
    }

    clearCastleActions();
    std::vector<std::pair<QString, std::string> > objects;
    if (roomId == "office") {
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть телефон"), "phone"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть стол"), "table"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть книги"), "books"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть окно"), "window"));
    } else if (roomId == "basement") {
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть бочки"), "barrels"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть своды"), "walls"));
    } else if (roomId == "alchemy") {
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть котлы"), "cauldrons"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть склянки"), "vials"));
    } else if (roomId == "library") {
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть стеллажи"), "shelves"));
        objects.push_back(std::make_pair(QStringLiteral("Осмотреть книги"), "library_books"));
    }

    for (std::size_t i = 0; i < objects.size(); ++i) {
        QPushButton* objectButton = makeButton(objects[i].first);
        castleActionLayout_->addWidget(objectButton, static_cast<int>(i / 2),
                                       static_cast<int>(i % 2));
        const std::string objectId = objects[i].second;
        connect(objectButton, &QPushButton::clicked, this, [this, objectId]() {
            inspectCastleObject(objectId);
        });
    }
    if (roomId == "office" && world_.orcsGuarding()) {
        castleStatus_->setText(QStringLiteral("Орки уже вызваны и держат ворота."));
    }
}

void MainWindow::inspectCastleObject(const std::string& objectId) {
    if (objectId == "phone") {
        castleText_->setText(QStringLiteral(
            "На тумбе лежит новый телефон. На клочке бумаги рядом записан номер орочьего отряда."));
        if (world_.orcsGuarding()) {
            castleStatus_->setText(QStringLiteral("Ты уже позвонил оркам."));
            showAfterCallChoices();
            return;
        }

        castleStatus_->setText(QStringLiteral("Позвонить по записанному номеру?"));
        clearCastleActions();
        QPushButton* callButton = makeButton(QStringLiteral("Позвонить оркам"), "primary");
        QPushButton* leaveButton = makeButton(QStringLiteral("Не звонить"));
        castleActionLayout_->addWidget(callButton, 0, 0);
        castleActionLayout_->addWidget(leaveButton, 0, 1);
        connect(callButton, &QPushButton::clicked, this, [this]() {
            world_.setOrcsGuarding(true);
            updateInventory();
            castleText_->setText(QStringLiteral(
                "Гудки. ГРОМ отвечает: «Босс, на связи. Ворота держим». "
                "На заднем плане слышен голос ГРЫМА: «Орки уже внутри периметра»."));
            castleStatus_->setText(QStringLiteral("Ты кладёшь трубку. Защита замка готова."));
            showAfterCallChoices();
        });
        connect(leaveButton, &QPushButton::clicked, this, [this]() {
            showCastleRoom("office");
            castleStatus_->setText(QStringLiteral(
                "Ты откладываешь телефон. Решение ещё можно изменить."));
        });
        return;
    }

    if (objectId == "table") {
        castleStatus_->setText(QStringLiteral(
            "Стол завален свитками, чертежами и недопитым чаем. Рядом лежат карты замка."));
    } else if (objectId == "books") {
        castleStatus_->setText(QStringLiteral(
            "Книги по боевой магии раскрыты на страницах об осаде."));
    } else if (objectId == "window") {
        castleStatus_->setText(QStringLiteral(
            "Внизу двора мерцают факелы. У ворот кто-то уже ходит."));
    } else if (objectId == "barrels") {
        castleStatus_->setText(QStringLiteral("Бочки пусты, на одной виден старый герб."));
    } else if (objectId == "walls") {
        castleStatus_->setText(QStringLiteral("По каменным стенам стекает вода."));
    } else if (objectId == "cauldrons") {
        castleStatus_->setText(QStringLiteral("В котлах остывает густое зелье."));
    } else if (objectId == "vials") {
        castleStatus_->setText(QStringLiteral("В склянках мерцают странные травы."));
    } else if (objectId == "shelves") {
        castleStatus_->setText(QStringLiteral("Стеллажи уходят под самый потолок."));
    } else if (objectId == "library_books") {
        castleStatus_->setText(QStringLiteral("На корешках видны пометки о старых осадах."));
    }
}

void MainWindow::showAfterCallChoices() {
    clearCastleActions();
    QPushButton* descendButton = makeButton(QStringLiteral("Спуститься посмотреть"));
    QPushButton* stayButton = makeButton(QStringLiteral("Остаться в кабинете"));
    castleActionLayout_->addWidget(descendButton, 0, 0);
    castleActionLayout_->addWidget(stayButton, 0, 1);
    connect(descendButton, &QPushButton::clicked, this, [this]() {
        castleText_->setText(QStringLiteral(
            "Ты спускаешься к воротам. Гром вскидывает руку: «Босс, мы на месте!» "
            "Копья воткнуты в землю, проход охраняется."));
        castleStatus_->setText(QStringLiteral("Ты киваешь и возвращаешься наверх."));
        clearCastleActions();
        QPushButton* officeButton = makeButton(QStringLiteral("Вернуться в кабинет"));
        castleActionLayout_->addWidget(officeButton, 0, 0);
        connect(officeButton, &QPushButton::clicked, this, [this]() {
            showCastleRoom("office");
            castleStatus_->setText(QStringLiteral("Орки расставлены. Защита замка готова."));
        });
    });
    connect(stayButton, &QPushButton::clicked, this, [this]() {
        showCastleRoom("office");
        castleStatus_->setText(QStringLiteral("Ты остаёшься в кабинете. Внизу — орки."));
    });
}

void MainWindow::clearCastleActions() {
    while (QLayoutItem* item = castleActionLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
}

void MainWindow::returnFromCastle() {
    advanceToScene(returnSceneId_);
}

void MainWindow::returnToMenu() {
    role_.reset();
    if (!world_.save()) {
        QMessageBox::warning(this, QStringLiteral("Сохранение не удалось"),
                             QStringLiteral("Не удалось записать файл прогресса."));
    }
    refreshProgress();
    screens_->setCurrentWidget(mainMenu_);
}

void MainWindow::updateInventory() {
    if (!inventoryLabel_) {
        return;
    }
    QStringList items;
    items << (world_.hasSword() ? QStringLiteral("Меч") : QStringLiteral("Без меча"));
    items << (world_.hasArmor() ? QStringLiteral("Броня") : QStringLiteral("Без брони"));
    if (world_.hasCoinPouch()) {
        items << QStringLiteral("Мешок с 50 монетами");
    }
    if (world_.orcsGuarding()) {
        items << QStringLiteral("Орки у ворот");
    }
    inventoryLabel_->setText(QStringLiteral("СОСТОЯНИЕ  ·  %1").arg(items.join("   •   ")));
}

void MainWindow::refreshProgress() {
    if (progressLabel_) {
        progressLabel_->setText(
            QStringLiteral("Открыто глав: %1 из 7    ·    Пройдено концовок: %2")
                .arg(world_.unlockedIteration())
                .arg(static_cast<int>(world_.completedEndings().size())));
    }
    rebuildChapterTree();
}
