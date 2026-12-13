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
#include <QGraphicsObject>
#include <QGraphicsPathItem>
#include <QGraphicsScene>
#include <QGraphicsSceneHoverEvent>
#include <QGraphicsSceneMouseEvent>
#include <QGraphicsView>
#include <QLabel>
#include <QLayoutItem>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <cmath>
#include <functional>
#include <utility>
#include <vector>

namespace {

const char* kRoomIds[] = {"basement", "alchemy", "library", "office"};
const char* kRoomTitles[] = {"Подвал", "Алхимическая", "Библиотека", "Кабинет"};

struct PlotEnding {
    const char* id;
    const char* title;
    const char* detail;
};

const PlotEnding kPlotEndings[][5] = {
    {{"sleep", "Сон", "не выполнил приказ"},
     {"strangle", "Удушение", "без меча"},
     {"no_chance", "Без шанса", "с мечом"}},
    {{"wizard_win", "Ловушки", "колдун подготовился"},
     {"wizard_lose", "Поражение", "не дал отпор"},
     {"wizard_surrender", "Сдача", "отдал золото"}},
    {{"burned", "Сожжён", "нет брони"},
     {"slain_melee", "Убит в рукопашной", "броня, нет меча"},
     {"honest_fight", "Честный бой", "броня и меч"}},
    {{"orc_bodyguards", "Орки-телохранители", "колдун вызвал орков"},
     {"no_preparation", "Без подготовки", "не подготовился"},
     {"paranoia", "Паранойя оправдалась", "колдун сидит"},
     {"too_confident", "Слишком уверен", "не заметил гонцов"}},
    {{"window_victory", "Победа через окно", "броня и меч"},
     {"exhausted", "Истощение", "дрался с орками"},
     {"frog_defeat", "Поражение у ворот", "не прошёл орков"},
     {"burned5", "Сожжён", "нет брони"},
     {"slain_melee5", "Убит в рукопашной", "нет меча"}},
    {{"ending_stay", "Остаться", "выбор пути 7Б · чай"},
     {"ending_battle", "Выйти на бой", "выбор пути 7А · битва"}},
    {{"ending_victory", "Цикл прерван", "разбил кристалл"},
     {"ending_mordred_killed", "Всё сначала", "добил колдуна"},
     {"ending_friendship", "Шашлыки", "поверил"},
     {"ending_dungeon", "Вечное заключение", "предал"},
     {"ending_defeat", "Падение героя", "ошибка в бою"}}
};

const int kPlotEndingCounts[] = {3, 3, 3, 4, 5, 2, 5};

const qreal kPlotCardWidth = 188.0;
const qreal kPlotCardHeight = 76.0;
const qreal kPlotCardGap = 18.0;
const qreal kPlotRowY = 182.0;

struct PlotColor {
    QColor fill;
    QColor border;
    QColor title;
    QColor detail;
};

const PlotColor kProgressColor = {
    QColor("#3d358e"), QColor("#8378ed"), QColor("#e6e2ff"), QColor("#bdb7f5")
};
const PlotColor kDeadEndColor = {
    QColor("#444444"), QColor("#999999"), QColor("#dedede"), QColor("#b8b8b8")
};
const PlotColor kBestEndingColor = {
    QColor("#075647"), QColor("#36b89a"), QColor("#b4f0de"), QColor("#6cceb1")
};
const PlotColor kCostEndingColor = {
    QColor("#663c08"), QColor("#e39700"), QColor("#ffd08a"), QColor("#efa325")
};
const PlotColor kLockedChapterColor = {
    QColor("#292a31"), QColor("#555762"), QColor("#a6a7ae"), QColor("#82838c")
};

class PlotNode : public QGraphicsObject {
public:
    PlotNode(const QString& title, const QString& detail, const QSizeF& size,
             const PlotColor& color, bool enabled, const QString& tooltip,
             std::function<void()> onClick = std::function<void()>())
        : size_(size)
        , color_(color)
        , enabled_(enabled)
        , hovered_(false)
        , title_(title)
        , detail_(detail)
        , tooltip_(tooltip)
        , onClick_(onClick) {
        setAcceptHoverEvents(true);
        setAcceptedMouseButtons(enabled ? Qt::LeftButton : Qt::NoButton);
        setToolTip(tooltip_);
    }

    QRectF boundingRect() const override {
        return QRectF(QPointF(0, 0), size_);
    }

    void paint(QPainter* painter, const QStyleOptionGraphicsItem*, QWidget*) override {
        painter->setRenderHint(QPainter::Antialiasing);
        QColor fill = color_.fill;
        QColor border = color_.border;
        if (hovered_ && enabled_) {
            fill = fill.lighter(118);
            border = border.lighter(115);
        }
        painter->setPen(QPen(border, 1.2));
        painter->setBrush(fill);
        painter->drawRoundedRect(boundingRect(), 15, 15);

        painter->setPen(color_.title);
        QFont titleFont = painter->font();
        titleFont.setPointSize(15);
        titleFont.setBold(true);
        painter->setFont(titleFont);
        painter->drawText(QRectF(8, 8, size_.width() - 16, 30),
                          Qt::AlignCenter | Qt::TextWordWrap, title_);

        painter->setPen(color_.detail);
        QFont detailFont = painter->font();
        detailFont.setPointSize(11);
        detailFont.setBold(false);
        painter->setFont(detailFont);
        painter->drawText(QRectF(8, 39, size_.width() - 16, 23),
                          Qt::AlignCenter | Qt::TextWordWrap, detail_);
    }

protected:
    void hoverEnterEvent(QGraphicsSceneHoverEvent*) override {
        hovered_ = true;
        update();
    }

    void hoverLeaveEvent(QGraphicsSceneHoverEvent*) override {
        hovered_ = false;
        update();
    }

    void mousePressEvent(QGraphicsSceneMouseEvent* event) override {
        if (enabled_ && onClick_) {
            onClick_();
        }
        event->accept();
    }

private:
    QSizeF size_;
    PlotColor color_;
    bool enabled_;
    bool hovered_;
    QString title_;
    QString detail_;
    QString tooltip_;
    std::function<void()> onClick_;
};

void addRoutedArrow(QGraphicsScene* scene, const std::vector<QPointF>& points,
                    const QColor& color) {
    if (points.size() < 2) {
        return;
    }

    QPainterPath path(points.front());
    for (std::size_t i = 1; i < points.size(); ++i) {
        path.lineTo(points[i]);
    }
    QGraphicsPathItem* line = scene->addPath(path, QPen(color, 2.2, Qt::SolidLine,
                                                         Qt::RoundCap, Qt::RoundJoin));
    line->setZValue(-1);
    const QPointF to = points.back();
    QPointF direction;
    for (std::size_t i = points.size() - 1; i > 0; --i) {
        const QPointF segment = points[i] - points[i - 1];
        const qreal length = std::sqrt(segment.x() * segment.x()
                                       + segment.y() * segment.y());
        if (length > 0.0) {
            direction = segment / length;
            break;
        }
    }
    const QPointF normal(-direction.y(), direction.x());
    const QPointF base = to - direction * 11.0;
    QPolygonF head;
    head << to << base + normal * 5.0 << base - normal * 5.0;
    QPainterPath headPath;
    headPath.addPolygon(head);
    headPath.closeSubpath();
    QGraphicsPathItem* arrow = scene->addPath(headPath);
    arrow->setPen(Qt::NoPen);
    arrow->setBrush(color);
    arrow->setZValue(-1);
}

void addArrow(QGraphicsScene* scene, const QPointF& from, const QPointF& to,
              const QColor& color) {
    addRoutedArrow(scene, {from, to}, color);
}

QString fromUtf8(const std::string& value) {
    return QString::fromUtf8(value.data(), static_cast<int>(value.size()));
}

QString mapNode(const Scene& scene, const char* id, const char* title) {
    const QString label = QString::fromUtf8(title);
    if (scene.location == id) {
        return QStringLiteral("<b style='color:#f0c878'>● %1</b>").arg(label);
    }
    return QStringLiteral("○ %1").arg(label);
}

QString renderLocationMap(const Scene& scene, bool hero, int iteration) {
    if (hero) {
        QString map = mapNode(scene, "home", "Дом")
            + QStringLiteral("<br>↓<br>")
            + mapNode(scene, "field", "Поле");
        const bool atForgeBranch = scene.id == "field_paths"
            || scene.id.find("forge") == 0;
        if (iteration >= 3 && atForgeBranch) {
            map += QStringLiteral("<br>&nbsp;&nbsp;└→ ")
                + mapNode(scene, "forge_trail", "Тропа к кузнице")
                + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;└→ ")
                + mapNode(scene, "forge", "Кузница");
        }
        map += QStringLiteral("<br>↓<br>")
            + mapNode(scene, "gates", "Ворота замка");
        if (iteration >= 5 && scene.location == "frog") {
            map += QStringLiteral("<br>&nbsp;&nbsp;└→ ")
                + mapNode(scene, "frog", "Жаба у ворот");
        }
        map += QStringLiteral("<br>↓<br>")
            + mapNode(scene, "castle", "Замок")
            + QStringLiteral("<br>↓<br>")
            + mapNode(scene, "stairs", "Лестница")
            + QStringLiteral("<br>↓<br>")
            + mapNode(scene, "wizard", "Комната колдуна");
        return map;
    }

    QString map = mapNode(scene, "wizard_study", "Кабинет")
        + QStringLiteral("<br>↓<br>")
        + mapNode(scene, "wizard_stairs", "Лестница")
        + QStringLiteral("<br>↓<br>")
        + mapNode(scene, "wizard_hall", "Зал")
        + QStringLiteral("<br>&nbsp;&nbsp;├→ ")
        + mapNode(scene, "wizard_exit", "Открытая дверь")
        + QStringLiteral("<br>&nbsp;&nbsp;└→ Комнаты:")
        + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;")
        + mapNode(scene, "wizard_basement", "Подвал")
        + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;")
        + mapNode(scene, "wizard_alchemy", "Алхимическая")
        + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;")
        + mapNode(scene, "wizard_library", "Библиотека")
        + QStringLiteral("<br>&nbsp;&nbsp;&nbsp;&nbsp;&nbsp;")
        + mapNode(scene, "wizard_office", "Кабинет (2 этаж)");
    Q_UNUSED(iteration);
    return map;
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
    : currentIteration_(0)
    , screens_(new QStackedWidget)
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
    , castleLocationMapLabel_(nullptr)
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
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(12);
    QPushButton* backButton = makeButton(QStringLiteral("←  Главное меню"), "back");
    layout->addWidget(backButton, 0, Qt::AlignLeft);
    layout->addWidget(makeLabel(QStringLiteral("Дерево сюжета"), "sectionTitle"));
    layout->addWidget(makeLabel(
        QStringLiteral("Все главы и концовки расположены в одну линию. Прокручивайте её по горизонтали; нажмите на открытую главу или финальный путь."),
        "muted"));

    chapterTree_ = new QGraphicsView;
    chapterTree_->setScene(new QGraphicsScene(chapterTree_));
    chapterTree_->setRenderHint(QPainter::Antialiasing);
    chapterTree_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    chapterTree_->setDragMode(QGraphicsView::ScrollHandDrag);
    chapterTree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    chapterTree_->setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    chapterTree_->setMinimumHeight(340);
    chapterTree_->setFrameShape(QFrame::NoFrame);
    chapterTree_->setStyleSheet(QStringLiteral(
        "QGraphicsView { background: #171717; border: 1px solid #343434; "
        "border-radius: 10px; }"
        "QScrollBar:horizontal, QScrollBar:vertical { background: #242424; "
        "border: 0; margin: 0; }"
        "QScrollBar::handle:horizontal, QScrollBar::handle:vertical { "
        "background: #555; border-radius: 5px; min-width: 24px; min-height: 24px; }"));
    layout->addWidget(chapterTree_, 1);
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
    QGraphicsScene* scene = chapterTree_->scene();
    scene->clear();

    const char* chapterTitles[] = {
        "Глава 1", "Глава 2", "Глава 3", "Глава 4",
        "Глава 5", "Глава 6", "Глава 7"
    };
    const char* chapterDetails[] = {
        "Герой · письмо", "Колдун · ловушки", "Герой · броня", "Колдун · орки",
        "Герой · окно", "Колдун · выбор", "Финал · 7А или 7Б"
    };
    const qreal left = 30.0;
    const qreal rowY = kPlotRowY;
    const qreal branchY = rowY + kPlotCardHeight + 62.0;
    const qreal finalBranchY = branchY + 36.0;
    const qreal centerY = rowY + kPlotCardHeight / 2.0;
    const qreal height = 470.0;
    const QSizeF cardSize(kPlotCardWidth, kPlotCardHeight);

    struct EndingLayout {
        int chapter;
        int routeIndex;
        QPointF position;
    };

    QPointF chapterPositions[7];
    std::vector<EndingLayout> endingLayouts;
    std::vector<QPointF> finalBattlePositions;
    std::vector<QPointF> finalPeacefulPositions;
    QPointF finalBattlePosition;
    QPointF finalPeacefulPosition;
    qreal cursorX = left;
    const bool chapterUnlocked[7] = {
        world_.unlockedIteration() >= 1, world_.unlockedIteration() >= 2,
        world_.unlockedIteration() >= 3, world_.unlockedIteration() >= 4,
        world_.unlockedIteration() >= 5, world_.unlockedIteration() >= 6,
        world_.unlockedIteration() >= 7
    };

    const auto addChapterNode = [this, scene, &chapterTitles, &chapterDetails,
                                 &chapterUnlocked, cardSize]
        (int chapter, const QPointF& position) {
            const int iteration = chapter + 1;
            const bool unlocked = chapterUnlocked[chapter];
            const bool battlePath = world_.getBattlePath();
            const PlotColor color = unlocked ? kProgressColor : kLockedChapterColor;
            PlotNode* node = new PlotNode(
                QString::fromUtf8(chapterTitles[chapter]),
                QString::fromUtf8(chapterDetails[chapter]), cardSize, color, unlocked,
                unlocked ? QStringLiteral("Нажмите, чтобы начать главу %1.").arg(iteration)
                         : QStringLiteral("Глава закрыта: сначала завершите предыдущую главу."),
                [this, iteration, battlePath]() {
                    if (iteration == 7) {
                        world_.setBattlePath(battlePath);
                    }
                    startIteration(iteration);
                });
            node->setPos(position);
            scene->addItem(node);
        };

    const auto endingColor = [](const PlotEnding& route, int chapter) {
        if (World::nextIterationForEnding(route.id) == chapter + 2) {
            return kProgressColor;
        }
        if (std::string(route.id) == "ending_friendship") {
            return kBestEndingColor;
        }
        if (std::string(route.id) == "ending_victory"
            || std::string(route.id) == "ending_dungeon") {
            return kCostEndingColor;
        }
        return kDeadEndColor;
    };
    const auto addEndingNode = [this, scene, cardSize, &endingColor]
        (const PlotEnding& route, int chapter, const QPointF& position) {
            const bool opensNext =
                World::nextIterationForEnding(route.id) == chapter + 2;
            QString title = QString::fromUtf8(route.title);
            if (world_.isEndingCompleted(route.id)) {
                title.prepend(QStringLiteral("✓ "));
            }
            const QString tooltip = opensNext
                ? QStringLiteral("Эта концовка открывает главу %1.").arg(chapter + 2)
                : QStringLiteral("Тупик: эта концовка не открывает следующую главу.");
            PlotNode* node = new PlotNode(title, QString::fromUtf8(route.detail),
                                          cardSize, endingColor(route, chapter),
                                          false, tooltip);
            node->setPos(position);
            scene->addItem(node);
        };

    for (int chapter = 0; chapter < 6; ++chapter) {
        chapterPositions[chapter] = QPointF(cursorX, rowY);
        addChapterNode(chapter, chapterPositions[chapter]);
        cursorX += kPlotCardWidth + kPlotCardGap;

        std::vector<int> routeOrder;
        for (int i = 0; i < kPlotEndingCounts[chapter]; ++i) {
            if (World::nextIterationForEnding(kPlotEndings[chapter][i].id)
                != chapter + 2) {
                routeOrder.push_back(i);
            }
        }
        for (int i = 0; i < kPlotEndingCounts[chapter]; ++i) {
            if (World::nextIterationForEnding(kPlotEndings[chapter][i].id)
                == chapter + 2) {
                routeOrder.push_back(i);
            }
        }

        for (std::size_t i = 0; i < routeOrder.size(); ++i) {
            const int routeIndex = routeOrder[i];
            const QPointF position(cursorX, rowY);
            endingLayouts.push_back(EndingLayout{chapter, routeIndex, position});
            addEndingNode(kPlotEndings[chapter][routeIndex], chapter + 1, position);
            cursorX += kPlotCardWidth + kPlotCardGap;
        }
    }

    chapterPositions[6] = QPointF(cursorX, rowY);
    addChapterNode(6, chapterPositions[6]);
    cursorX += kPlotCardWidth + kPlotCardGap;

    const bool finalUnlocked = chapterUnlocked[6];
    PlotNode* battleNode = new PlotNode(
        QStringLiteral("7А"), QStringLiteral("битва"), cardSize,
        finalUnlocked ? kProgressColor : kLockedChapterColor, finalUnlocked,
        finalUnlocked ? QStringLiteral("Начать финал: битва.")
                      : QStringLiteral("Глава закрыта: сначала завершите предыдущую главу."),
        [this]() {
            world_.setBattlePath(true);
            startIteration(7);
        });
    finalBattlePosition = QPointF(cursorX, rowY);
    battleNode->setPos(finalBattlePosition);
    scene->addItem(battleNode);
    cursorX += kPlotCardWidth + kPlotCardGap;

    const int battleEndingIndices[] = {4, 1, 0};
    for (std::size_t i = 0; i < sizeof(battleEndingIndices) / sizeof(battleEndingIndices[0]); ++i) {
        const int routeIndex = battleEndingIndices[i];
        const QPointF position(cursorX, rowY);
        finalBattlePositions.push_back(position);
        endingLayouts.push_back(EndingLayout{6, routeIndex, position});
        addEndingNode(kPlotEndings[6][routeIndex], 7, position);
        cursorX += kPlotCardWidth + kPlotCardGap;
    }

    PlotNode* peacefulNode = new PlotNode(
        QStringLiteral("7Б"), QStringLiteral("чай"), cardSize,
        finalUnlocked ? kProgressColor : kLockedChapterColor, finalUnlocked,
        finalUnlocked ? QStringLiteral("Начать финал: мирный путь.")
                      : QStringLiteral("Глава закрыта: сначала завершите предыдущую главу."),
        [this]() {
            world_.setBattlePath(false);
            startIteration(7);
        });
    finalPeacefulPosition = QPointF(cursorX, rowY);
    peacefulNode->setPos(finalPeacefulPosition);
    scene->addItem(peacefulNode);
    cursorX += kPlotCardWidth + kPlotCardGap;

    const int peacefulEndingIndices[] = {3, 2};
    for (std::size_t i = 0; i < sizeof(peacefulEndingIndices) / sizeof(peacefulEndingIndices[0]); ++i) {
        const int routeIndex = peacefulEndingIndices[i];
        const QPointF position(cursorX, rowY);
        finalPeacefulPositions.push_back(position);
        endingLayouts.push_back(EndingLayout{6, routeIndex, position});
        addEndingNode(kPlotEndings[6][routeIndex], 7, position);
        cursorX += kPlotCardWidth + kPlotCardGap;
    }

    const QColor branchColor("#777777");
    for (int chapter = 0; chapter < 6; ++chapter) {
        std::vector<QPointF> positions;
        for (std::size_t i = 0; i < endingLayouts.size(); ++i) {
            if (endingLayouts[i].chapter == chapter) {
                positions.push_back(endingLayouts[i].position);
            }
        }
        const QPointF chapterPosition = chapterPositions[chapter];
        const QPointF source(chapterPosition.x() + kPlotCardWidth / 2.0,
                             chapterPosition.y() + kPlotCardHeight);
        for (std::size_t i = 0; i < positions.size(); ++i) {
            const QPointF target(positions[i].x() + kPlotCardWidth / 2.0,
                                 positions[i].y() + kPlotCardHeight);
            addRoutedArrow(scene,
                           {source, QPointF(source.x(), branchY),
                            QPointF(target.x(), branchY), target},
                           branchColor);
        }
    }

    const QPointF finalSource(chapterPositions[6].x() + kPlotCardWidth / 2.0,
                              chapterPositions[6].y() + kPlotCardHeight);
    for (std::size_t i = 0; i < 2; ++i) {
        const QPointF target = i == 0 ? finalBattlePosition : finalPeacefulPosition;
        addRoutedArrow(scene,
                       {finalSource, QPointF(finalSource.x(), branchY),
                        QPointF(target.x() + kPlotCardWidth / 2.0, branchY),
                        QPointF(target.x() + kPlotCardWidth / 2.0,
                                target.y() + kPlotCardHeight)},
                       branchColor);
    }

    const QPointF battleSource(finalBattlePosition.x() + kPlotCardWidth / 2.0,
                               finalBattlePosition.y() + kPlotCardHeight);
    for (std::size_t i = 0; i < finalBattlePositions.size(); ++i) {
        const QPointF target(finalBattlePositions[i].x() + kPlotCardWidth / 2.0,
                             finalBattlePositions[i].y() + kPlotCardHeight);
        addRoutedArrow(scene,
                       {battleSource, QPointF(battleSource.x(), finalBranchY),
                        QPointF(target.x(), finalBranchY), target},
                       branchColor);
    }

    const QPointF peacefulSource(finalPeacefulPosition.x() + kPlotCardWidth / 2.0,
                                finalPeacefulPosition.y() + kPlotCardHeight);
    for (std::size_t i = 0; i < finalPeacefulPositions.size(); ++i) {
        const QPointF target(finalPeacefulPositions[i].x() + kPlotCardWidth / 2.0,
                             finalPeacefulPositions[i].y() + kPlotCardHeight);
        addRoutedArrow(scene,
                       {peacefulSource, QPointF(peacefulSource.x(), finalBranchY),
                        QPointF(target.x(), finalBranchY), target},
                       branchColor);
    }

    for (std::size_t i = 0; i < endingLayouts.size(); ++i) {
        const EndingLayout& ending = endingLayouts[i];
        const PlotEnding& route = kPlotEndings[ending.chapter][ending.routeIndex];
        const int nextIteration = World::nextIterationForEnding(route.id);
        if (nextIteration != ending.chapter + 2 || nextIteration > 7) {
            continue;
        }
        const QPointF nextChapter = chapterPositions[nextIteration - 1];
        const QPointF from(ending.position.x() + kPlotCardWidth, centerY);
        const QPointF to(nextChapter.x(), centerY);
        if (std::string(route.id) == "ending_stay") {
            const qreal upperLane = rowY - 28.0;
            addRoutedArrow(scene,
                           {from, QPointF(from.x() + 10.0, upperLane),
                            QPointF(to.x() - 10.0, upperLane),
                            QPointF(to.x() - 10.0, centerY), to},
                           kProgressColor.border);
        } else {
            addArrow(scene, from, to, kProgressColor.border);
        }
    }

    const qreal legendY = 405.0;
    const PlotColor legendColors[] = {
        kProgressColor, kDeadEndColor, kBestEndingColor, kCostEndingColor
    };
    const char* legendLabels[] = {
        "победа, путь дальше", "тупик, перезапуск",
        "лучший финал", "конец с ценой"
    };
    for (int i = 0; i < 4; ++i) {
        const qreal x = left + i * 290.0;
        QPainterPath swatchPath;
        swatchPath.addRoundedRect(QRectF(x, legendY, 24, 24), 6, 6);
        scene->addPath(swatchPath, QPen(legendColors[i].border),
                       QBrush(legendColors[i].fill));
        QGraphicsTextItem* label = scene->addText(QString::fromUtf8(legendLabels[i]));
        label->setDefaultTextColor(QColor("#c8c8c8"));
        label->setFont(QFont(QStringLiteral("Avenir Next"), 12));
        label->setPos(x + 34, legendY - 2);
    }

    QGraphicsTextItem* restartLegend = scene->addText(QStringLiteral("↻ возврат назад"));
    restartLegend->setDefaultTextColor(QColor("#b8b8b8"));
    restartLegend->setFont(QFont(QStringLiteral("Avenir Next"), 12));
    restartLegend->setPos(left + 4 * 290.0, legendY - 2);

    scene->setSceneRect(0, 0, cursorX + left, height);
    chapterTree_->resetTransform();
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
    castleLocationMapLabel_ = makeLabel(QString(), "locationMap");
    castleLocationMapLabel_->setTextFormat(Qt::RichText);
    layout->addWidget(castleLocationMapLabel_);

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
    currentIteration_ = iteration;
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
    if (role_ && !scene.location.empty()) {
        locationMapLabel_->setText(
            renderLocationMap(scene, role_->getName() == "Герой", currentIteration_));
        locationMapLabel_->setVisible(true);
    } else {
        locationMapLabel_->clear();
        locationMapLabel_->setVisible(false);
    }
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
    castleLocationMapLabel_->setText(
        renderLocationMap(currentScene_, false, currentIteration_));
    showCastleRoom("basement");
    castleStatus_->setText(world_.orcsGuarding()
                               ? QStringLiteral("Орки уже вызваны.")
                               : QStringLiteral("Выберите комнату для осмотра."));
    screens_->setCurrentWidget(castleScreen_);
}

void MainWindow::showCastleRoom(const std::string& roomId) {
    if (castleLocationMapLabel_ && role_) {
        Scene mapScene = currentScene_;
        mapScene.location = "wizard_" + roomId;
        castleLocationMapLabel_->setText(
            renderLocationMap(mapScene, false, currentIteration_));
    }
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
        world_.setHasMap(true);
    } else if (objectId == "books") {
        castleStatus_->setText(QStringLiteral(
            "Книги по боевой магии раскрыты на страницах об осаде."));
    } else if (objectId == "window") {
        castleStatus_->setText(QStringLiteral(
            "Внизу двора мерцают факелы. У ворот кто-то уже ходит."));
    } else if (objectId == "barrels") {
        castleStatus_->setText(QStringLiteral("Бочки пусты, на одной виден старый герб."));
        world_.setHasKey(true);
    } else if (objectId == "walls") {
        castleStatus_->setText(QStringLiteral("По каменным стенам стекает вода."));
    } else if (objectId == "cauldrons") {
        castleStatus_->setText(QStringLiteral("В котлах остывает густое зелье."));
    } else if (objectId == "vials") {
        castleStatus_->setText(QStringLiteral("В склянках мерцают странные травы."));
        world_.setHasPotion(true);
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
    if (world_.hasMap()) {
        items << QStringLiteral("Карта");
    }
    if (world_.hasPotion()) {
        items << QStringLiteral("Зелье");
    }
    if (world_.hasKey()) {
        items << QStringLiteral("Ключ");
    }
    items << QStringLiteral("Силы: %1/3").arg(world_.strength());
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
