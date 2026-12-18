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
#include <QInputDialog>
#include <QLabel>
#include <QLayoutItem>
#include <QLineEdit>
#include <QMessageBox>
#include <QPainter>
#include <QPainterPath>
#include <QPolygonF>
#include <QPixmap>
#include <QPushButton>
#include <QScrollArea>
#include <QStackedWidget>
#include <QStringList>
#include <QVBoxLayout>
#include <QWidget>

#include <cmath>
#include <functional>
#include <map>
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
    {{"wizard_win", "Отпор", "колдун защитил золото"},
     {"wizard_lose", "Разговор", "герой не поверил"}},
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
     {"ending_friendship", "Дружба", "поверил"},
     {"ending_dungeon", "Вечное заточение", "предал"},
     {"ending_defeat", "Падение героя", "ошибка в бою"}}
};

const int kPlotEndingCounts[] = {3, 2, 3, 4, 5, 2, 5};

const qreal kPlotCardWidth = 188.0;
const qreal kPlotCardHeight = 76.0;
const qreal kPlotChapterGap = 56.0;
const qreal kPlotGroupGap = 72.0;
const qreal kPlotOutcomeGap = 12.0;
const qreal kPlotChapterCenterY = 285.0;

struct PlotColor {
    QColor fill;
    QColor border;
    QColor title;
    QColor detail;
};

const PlotColor kProgressColor = {
    QColor("#4b61c8"), QColor("#f1f0eb"), QColor("#ffffff"), QColor("#e1e6ff")
};
const PlotColor kDeadEndColor = {
    QColor("#1b1e2d"), QColor("#71839a"), QColor("#f1f0eb"), QColor("#9ab7c6")
};
const PlotColor kBestEndingColor = {
    QColor("#1b1e2d"), QColor("#ffd078"), QColor("#ffd078"), QColor("#9ab7c6")
};
const PlotColor kCostEndingColor = {
    QColor("#1b1e2d"), QColor("#ed7959"), QColor("#ed7959"), QColor("#9ab7c6")
};
const PlotColor kLockedChapterColor = {
    QColor("#1b1e2d"), QColor("#45536b"), QColor("#738199"), QColor("#596f89")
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
        painter->setRenderHint(QPainter::Antialiasing, false);
        painter->setRenderHint(QPainter::TextAntialiasing, false);
        QColor fill = color_.fill;
        QColor border = color_.border;
        if (hovered_ && enabled_) {
            fill = fill.lighter(118);
            border = border.lighter(115);
        }
        QPainterPath outline;
        const qreal notch = 6.0;
        const qreal width = size_.width();
        const qreal height = size_.height();
        outline.moveTo(notch, 0);
        outline.lineTo(width - notch, 0);
        outline.lineTo(width - notch, 4);
        outline.lineTo(width, 4);
        outline.lineTo(width, height - 4);
        outline.lineTo(width - notch, height - 4);
        outline.lineTo(width - notch, height);
        outline.lineTo(notch, height);
        outline.lineTo(notch, height - 4);
        outline.lineTo(0, height - 4);
        outline.lineTo(0, 4);
        outline.lineTo(notch, 4);
        outline.closeSubpath();
        painter->setPen(QPen(border, 2.0));
        painter->setBrush(fill);
        painter->drawPath(outline);

        painter->setPen(color_.title);
        QFont titleFont(QStringLiteral("Menlo"), 14);
        titleFont.setBold(true);
        painter->setFont(titleFont);
        painter->drawText(QRectF(8, 7, size_.width() - 16, 31),
                          Qt::AlignCenter | Qt::TextWordWrap, title_);

        painter->setPen(color_.detail);
        QFont detailFont(QStringLiteral("Menlo"), 10);
        painter->setFont(detailFont);
        painter->drawText(QRectF(8, 41, size_.width() - 16, 24),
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
    QGraphicsPathItem* line = scene->addPath(path, QPen(color, 2.0, Qt::SolidLine,
                                                         Qt::SquareCap, Qt::MiterJoin));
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

void addFanOut(QGraphicsScene* scene, const QPointF& source,
               const std::vector<QPointF>& targets, qreal railX,
               const QColor& color) {
    const QPointF sourceAnchor(source.x() + kPlotCardWidth,
                               source.y() + kPlotCardHeight / 2.0);
    for (std::size_t i = 0; i < targets.size(); ++i) {
        const QPointF targetCenter(targets[i].x(),
                                   targets[i].y() + kPlotCardHeight / 2.0);
        addRoutedArrow(scene,
                       {sourceAnchor, QPointF(railX, sourceAnchor.y()),
                        QPointF(railX, targetCenter.y()),
                        QPointF(targetCenter.x() - 3.0, targetCenter.y())},
                       color);
    }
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

QString renderLocationMap(const Scene& scene, bool hero, int iteration,
                          bool battlePath = true) {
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
        if (iteration >= 7 && battlePath) {
            map += QStringLiteral("<br>↓<br>")
                + mapNode(scene, "wizard", "Колдун");
            return map;
        }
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

    if (iteration == 2) {
        return mapNode(scene, "wizard_study", "Кабинет колдуна");
    }
    QString map = mapNode(scene, "wizard_study", "Кабинет")
        + QStringLiteral("<br>↓<br>")
        + mapNode(scene, "wizard_stairs", "Лестница")
        + QStringLiteral("<br>↓<br>")
        + mapNode(scene, "wizard_hall", "Коридор")
        + QStringLiteral("<br>Комнаты:");
    map += QStringLiteral("<br>· ")
        + mapNode(scene, "wizard_basement", "Подвал")
        + QStringLiteral("<br>· ")
        + mapNode(scene, "wizard_alchemy", "Алхимическая")
        + QStringLiteral("<br>· ")
        + mapNode(scene, "wizard_library", "Библиотека");
    return map;
}

QBrush checkerboardBrush() {
    QPixmap texture(16, 16);
    texture.fill(QColor("#1b1e2d"));
    QPainter painter(&texture);
    painter.fillRect(0, 0, 8, 8, QColor("#24283a"));
    painter.fillRect(8, 8, 8, 8, QColor("#24283a"));
    return QBrush(texture);
}

QLabel* makeLabel(const QString& text, const QString& styleClass = QString()) {
    QLabel* label = new QLabel(text);
    label->setWordWrap(true);
    if (!styleClass.isEmpty()) {
        label->setProperty("class", styleClass);
    }
    return label;
}

const QPixmap& heroPortrait() {
    static const QPixmap portrait(
        QString::fromStdString(gameDataFile("images/hero.png")));
    return portrait;
}

const QPixmap& wizardPortrait() {
    static const QPixmap portrait(
        QString::fromStdString(gameDataFile("images/wizard.png")));
    return portrait;
}

const char* endingArtworkFile(const std::string& endingId) {
    static const std::map<std::string, const char*> artworkFiles = {
        {"burned", "sozhzhen3.png"},
        {"burned5", "sozhzhen.png"},
        {"ending_battle", "bitva.png"},
        {"ending_defeat", "porazhenie_v_boyu.png"},
        {"ending_dungeon", "podval.png"},
        {"ending_friendship", "druzhba.png"},
        {"ending_mordred_killed", "posledniy_udar.png"},
        {"ending_stay", "zamok.png"},
        {"ending_victory", "pobeda.png"},
        {"exhausted", "iznemozhenie.png"},
        {"frog_defeat", "orki.png"},
        {"frog_prank", "prank.png"},
        {"honest_fight", "chestny_boy3.png"},
        {"no_chance", "bez_shansa.png"},
        {"no_preparation", "bez_podgotovki.png"},
        {"orc_bodyguards", "okhrana_orkov.png"},
        {"paranoia", "paranoia.png"},
        {"slain_melee", "ubit_v_rukopashnoy3.png"},
        {"slain_melee5", "ubit_v_rukopashnoy.png"},
        {"sleep", "son.png"},
        {"strangle", "udushenie.png"},
        {"too_confident", "samouverennost.png"},
        {"window_victory", "okno.png"},
        {"wizard_lose", "razgovor.png"},
        {"wizard_win", "otpor.png"}
    };
    const std::map<std::string, const char*>::const_iterator it =
        artworkFiles.find(endingId);
    return it == artworkFiles.end() ? nullptr : it->second;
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
    , backstoryPage_(nullptr)
    , gameScreen_(nullptr)
    , castleScreen_(nullptr)
    , endingScreen_(nullptr)
    , chapterTree_(nullptr)
    , progressLabel_(nullptr)
    , playButton_(nullptr)
    , sceneTitle_(nullptr)
    , sceneArt_(nullptr)
    , locationMapLabel_(nullptr)
    , sceneText_(nullptr)
    , inventoryLabel_(nullptr)
    , endingTitle_(nullptr)
    , endingArt_(nullptr)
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
    backstoryPage_ = createBackstoryPage();
    gameScreen_ = createGameScreen();
    castleScreen_ = createCastleScreen();
    endingScreen_ = new QWidget;
    QVBoxLayout* endingLayout = new QVBoxLayout(endingScreen_);
    endingLayout->setContentsMargins(32, 24, 32, 24);
    endingLayout->setSpacing(18);
    endingLayout->addStretch(1);
    QFrame* endingPanel = new QFrame;
    endingPanel->setObjectName(QStringLiteral("endingPanel"));
    endingPanel->setMinimumWidth(760);
    endingPanel->setMaximumWidth(1800);
    QVBoxLayout* endingPanelLayout = new QVBoxLayout(endingPanel);
    endingPanelLayout->setContentsMargins(34, 30, 34, 30);
    endingPanelLayout->setSpacing(18);
    QLabel* endingCategory = makeLabel(QStringLiteral("Концовка"), "panelLabel");
    endingCategory->setMaximumWidth(180);
    endingCategory->setMaximumHeight(44);
    endingCategory->setWordWrap(false);
    endingPanelLayout->addWidget(endingCategory, 0, Qt::AlignLeft);
    endingTitle_ = makeLabel(QString(), "endingTitle");
    endingArt_ = makeLabel(QString(), "endingArt");
    endingArt_->setFixedSize(332, 192);
    endingArt_->setAlignment(Qt::AlignCenter);
    endingText_ = makeLabel(QString(), "endingText");
    endingText_->setMinimumHeight(260);
    endingPanelLayout->addWidget(endingTitle_);
    QHBoxLayout* endingContent = new QHBoxLayout;
    endingContent->setSpacing(18);
    endingContent->addWidget(endingArt_, 0, Qt::AlignTop);
    endingContent->addWidget(endingText_, 1);
    endingPanelLayout->addLayout(endingContent, 1);
    endingLayout->addWidget(endingPanel, 1, Qt::AlignHCenter);
    QPushButton* menuButton = makeButton(QStringLiteral("Закрыть книгу"), "secondary");
    menuButton->setMaximumWidth(420);
    endingLayout->addWidget(menuButton, 0, Qt::AlignLeft);
    endingLayout->addStretch(1);

    screens_->addWidget(mainMenu_);
    screens_->addWidget(chapterMap_);
    screens_->addWidget(backstoryPage_);
    screens_->addWidget(gameScreen_);
    screens_->addWidget(castleScreen_);
    screens_->addWidget(endingScreen_);
    setCentralWidget(screens_);
    QPalette backdrop = screens_->palette();
    backdrop.setBrush(QPalette::Window, checkerboardBrush());
    screens_->setPalette(backdrop);
    screens_->setAutoFillBackground(true);
    refreshProgress();
    connect(menuButton, &QPushButton::clicked, this, [this]() { returnToMenu(); });

    setStyleSheet(QStringLiteral(
        "QMainWindow { background: #1b1e2d; }"
        "QWidget { color: #f1f0eb; font-family: Menlo, 'Courier New', Arial; "
        "font-size: 14px; }"
        "QFrame#mainMenuCard { background: #191d2d; border: 3px solid #f1f0eb; }"
        "QFrame#gamePanel, QFrame#sidebarPanel, QFrame#endingPanel { "
        "background: #1b1e2d; border: 3px solid #f1f0eb; }"
        "QLabel[class='eyebrow'] { color: #ffd078; font-size: 13px; "
        "font-weight: 700; letter-spacing: 1px; }"
        "QLabel[class='seal'] { color: #ffd078; background: #191d2d; "
        "border: 3px solid #ffd078; border-radius: 0; font-size: 32px; font-weight: 700; }"
        "QLabel[class='title'] { color: #f1f0eb; font-size: 34px; font-weight: 700; }"
        "QLabel[class='subtitle'] { color: #9ab7c6; font-size: 16px; }"
        "QLabel[class='sectionTitle'] { color: #f1f0eb; font-size: 26px; font-weight: 700; }"
        "QLabel[class='muted'] { color: #9ab7c6; font-size: 14px; }"
        "QLabel[class='progress'] { color: #9ab7c6; font-size: 14px; font-weight: 700; }"
        "QLabel[class='art'] { background: transparent; color: #ffd078; "
        "border: 0; border-radius: 0; padding: 10px; "
        "font-family: Menlo, 'Courier New', Arial; font-size: 16px; }"
        "QLabel[class='endingArt'] { background: #10131d; "
        "border: 2px solid #ffd078; padding: 2px; }"
        "QLabel[class='story'] { background: transparent; color: #f1f0eb; "
        "border: 0; border-radius: 0; padding: 14px; font-size: 17px; }"
        "QLabel[class='panelLabel'] { color: #ffd078; background: #1b1e2d; "
        "border: 2px solid #f1f0eb; padding: 5px 8px; font-size: 13px; "
        "font-weight: 700; }"
        "QLabel[class='locationMap'] { background: #1b1e2d; color: #9ab7c6; "
        "border: 2px solid #596f89; border-radius: 0; padding: 12px; font-size: 14px; }"
        "QLabel[class='inventory'] { color: #f1f0eb; background: #1b1e2d; "
        "border: 2px solid #596f89; border-radius: 0; padding: 12px; }"
        "QLabel[class='endingTitle'] { color: #ffd078; font-size: 28px; font-weight: 700; }"
        "QLabel[class='endingText'] { color: #f1f0eb; font-size: 17px; "
        "background: transparent; border: 0; border-radius: 0; padding: 12px; }"
        "QFrame#menuRule { background: #ffd078; border: 0; max-width: 420px; "
        "max-height: 1px; }"
        "QPushButton { background: #1b1e2d; border: 2px solid #9ab7c6; "
        "border-radius: 0; padding: 12px 16px; color: #f1f0eb; "
        "font-size: 15px; text-align: left; }"
        "QPushButton:hover { background: #293149; border-color: #ffd078; color: #ffd078; }"
        "QPushButton[class='primary'] { background: #ffd078; border: 2px solid #ffd078; "
        "color: #191d2d; font-weight: 700; }"
        "QPushButton[class='primary']:hover { background: #ffe09b; }"
        "QPushButton[class='secondary'] { background: #f1f0eb; border: 2px solid #f1f0eb; "
        "color: #191d2d; font-weight: 700; }"
        "QPushButton[class='secondary']:hover { background: #ffd078; border-color: #ffd078; }"
        "QPushButton[class='choice'] { background: #1b1e2d; border: 2px solid #596f89; "
        "color: #f1f0eb; min-height: 48px; padding: 8px 12px; font-weight: 700; }"
        "QPushButton[class='choice']:hover { background: #293149; "
        "border-color: #ffd078; color: #ffd078; }"
        "QPushButton[class='chapter'] { min-height: 84px; font-size: 16px; "
        "font-weight: 600; }"
        "QPushButton[class='chapter']:disabled { color: #738199; "
        "background: #1b1e2d; border-color: #45536b; }"
        "QPushButton[class='back'] { background: transparent; border: 0; "
        "color: #9ab7c6; padding-left: 0; }"
        "QPushButton[class='back']:hover { color: #ffd078; background: transparent; }"
        "QScrollArea { background: transparent; border: 0; }"
        "QScrollArea > QWidget > QWidget { background: transparent; }"
    ));
}

QWidget* MainWindow::createMainMenu() {
    QWidget* page = new QWidget;
    QVBoxLayout* pageLayout = new QVBoxLayout(page);
    pageLayout->setContentsMargins(32, 24, 32, 24);
    pageLayout->addStretch(1);

    QFrame* card = new QFrame;
    card->setObjectName(QStringLiteral("mainMenuCard"));
    card->setMinimumWidth(760);
    card->setMaximumWidth(1100);
    QVBoxLayout* layout = new QVBoxLayout(card);
    layout->setContentsMargins(54, 42, 54, 38);
    layout->setSpacing(18);

    QLabel* seal = makeLabel(QString(), "seal");
    seal->setAlignment(Qt::AlignCenter);
    seal->setFixedSize(72, 72);
    const QPixmap menuIcon(QString::fromStdString(gameDataFile("images/menu_icon.png")));
    seal->setPixmap(menuIcon.scaled(seal->size(), Qt::KeepAspectRatio,
                                    Qt::SmoothTransformation));
    layout->addWidget(seal, 0, Qt::AlignHCenter);
    QLabel* eyebrow = makeLabel(QStringLiteral("ЛЕТОПИСЬ КОРОЛЕВСТВА"), "eyebrow");
    eyebrow->setAlignment(Qt::AlignCenter);
    layout->addWidget(eyebrow);
    QLabel* title = makeLabel(QStringLiteral("Письмо короля"), "title");
    title->setAlignment(Qt::AlignCenter);
    layout->addWidget(title);

    QLabel* subtitle = makeLabel(
        QStringLiteral("Письмо уже в руках.\nДорога к замку начинается за околицей."),
        "subtitle");
    subtitle->setMaximumWidth(760);
    subtitle->setMinimumHeight(64);
    subtitle->setAlignment(Qt::AlignCenter);
    layout->addWidget(subtitle, 0, Qt::AlignHCenter);

    QFrame* rule = new QFrame;
    rule->setObjectName(QStringLiteral("menuRule"));
    rule->setFixedHeight(1);
    layout->addWidget(rule, 0, Qt::AlignHCenter);

    playButton_ = makeButton(QStringLiteral("Сломать печать"), "primary");
    playButton_->setFixedWidth(500);
    layout->addWidget(playButton_, 0, Qt::AlignHCenter);
    QPushButton* chaptersButton = makeButton(QStringLiteral("Летопись"), "secondary");
    QPushButton* backstoryButton = makeButton(QStringLiteral("Предыстория"), "secondary");
    QHBoxLayout* secondaryButtons = new QHBoxLayout;
    secondaryButtons->setSpacing(18);
    secondaryButtons->addWidget(chaptersButton, 1);
    secondaryButtons->addWidget(backstoryButton, 1);
    layout->addLayout(secondaryButtons);

    progressLabel_ = makeLabel(QString(), "progress");
    progressLabel_->setAlignment(Qt::AlignCenter);
    layout->addWidget(progressLabel_);

    pageLayout->addWidget(card, 0, Qt::AlignHCenter);
    pageLayout->addStretch(1);

    connect(playButton_, &QPushButton::clicked, this, [this]() {
        const int iteration = world_.resumeIteration() > 0 ? world_.resumeIteration() : 1;
        startIteration(iteration);
    });
    connect(chaptersButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(chapterMap_);
    });
    connect(backstoryButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(backstoryPage_);
    });
    return page;
}

QWidget* MainWindow::createChapterMap() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(28, 22, 28, 24);
    layout->setSpacing(12);
    QPushButton* backButton = makeButton(QStringLiteral("←  Закрыть книгу"), "back");
    layout->addWidget(backButton, 0, Qt::AlignLeft);
    layout->addWidget(makeLabel(QStringLiteral("Летопись"), "sectionTitle"));

    chapterTree_ = new QGraphicsView;
    chapterTree_->setScene(new QGraphicsScene(chapterTree_));
    chapterTree_->setRenderHint(QPainter::Antialiasing, false);
    chapterTree_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    chapterTree_->setDragMode(QGraphicsView::ScrollHandDrag);
    chapterTree_->setHorizontalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    chapterTree_->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    chapterTree_->setMinimumHeight(420);
    chapterTree_->setFrameShape(QFrame::NoFrame);
    chapterTree_->setStyleSheet(QStringLiteral(
        "QGraphicsView { background: #1b1e2d; border: 3px solid #f1f0eb; "
        "border-radius: 0; }"
        "QScrollBar:horizontal, QScrollBar:vertical { background: #202333; "
        "border: 0; margin: 0; }"
        "QScrollBar::handle:horizontal, QScrollBar::handle:vertical { "
        "background: #596f89; border-radius: 0; min-width: 24px; min-height: 24px; }"));
    layout->addWidget(chapterTree_, 1);
    rebuildChapterTree();

    connect(backButton, &QPushButton::clicked, this, [this]() {
        screens_->setCurrentWidget(mainMenu_);
    });
    return page;
}

QWidget* MainWindow::createBackstoryPage() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(32, 24, 32, 28);
    layout->setSpacing(18);

    QPushButton* backButton = makeButton(QStringLiteral("←  В главное меню"), "back");
    layout->addWidget(backButton, 0, Qt::AlignLeft);
    layout->addWidget(makeLabel(QStringLiteral("Предыстория"), "sectionTitle"));

    QFrame* panel = new QFrame;
    panel->setObjectName(QStringLiteral("endingPanel"));
    QVBoxLayout* panelLayout = new QVBoxLayout(panel);
    panelLayout->setContentsMargins(32, 28, 32, 28);
    QLabel* story = makeLabel(QString(), "story");
    story->setTextFormat(Qt::RichText);
    story->setText(QStringLiteral(
        "<p><b>Королевство</b><br>"
        "Королевство лежит между морем и северными холмами. Король правит им давно "
        "и не любит, когда ему возражают. При дворе его слушаются все, кроме тех, "
        "кто когда-то осмелился сказать «нет».</p>"
        "<p><b>Колдун</b><br>"
        "Мордред служил при дворе магом. Он читал книги, считал звёзды и учил "
        "королевскую дочь разбирать их знаки. Потом поссорился с королём, и тот "
        "изгнал его на север. С тех пор колдун живёт в старом замке на холме, пьёт "
        "чай по вечерам и не выходит к людям. Про него в деревне рассказывают "
        "страшное, но никто не видел его дольше минуты.</p>"
        "<p><b>Рыцарь</b><br>"
        "У подножия холма живёт Эдвард. Он не умён, зато храбр и честен. Он верит "
        "каждому слову короля: сказали идти, значит, идёт. Вопросов он не задаёт.</p>"
        "<p><b>Пропажа</b><br>"
        "Однажды утром во дворце опустели сундуки с казной. Принцессу в тот же день "
        "перестали видеть на балконе, и придворные шепчутся, что она больна. Король "
        "молчит, а к вечеру в деревню скачут гонцы с письмом.</p>"));
    story->setWordWrap(true);
    story->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    panelLayout->addWidget(story);
    layout->addWidget(panel, 1);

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
        "Герой · письмо", "Колдун · отпор или разговор", "Герой · броня", "Колдун · орки",
        "Герой · окно", "Колдун · выбор", "Финал · 7А или 7Б"
    };
    const qreal left = 30.0;
    const qreal rowY = kPlotChapterCenterY - kPlotCardHeight / 2.0;
    const qreal centerY = kPlotChapterCenterY;
    const QSizeF cardSize(kPlotCardWidth, kPlotCardHeight);

    QPointF chapterPositions[7];
    std::vector<QPointF> routePositions[6];
    std::vector<int> routeOrder[6];
    std::vector<QPointF> finalBattlePositions;
    std::vector<QPointF> finalPeacefulPositions;
    QPointF finalBattleRoot;
    QPointF finalPeacefulRoot;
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

        for (int i = 0; i < kPlotEndingCounts[chapter]; ++i) {
            if (World::nextIterationForEnding(kPlotEndings[chapter][i].id)
                != chapter + 2) {
                routeOrder[chapter].push_back(i);
            }
        }
        for (int i = 0; i < kPlotEndingCounts[chapter]; ++i) {
            if (World::nextIterationForEnding(kPlotEndings[chapter][i].id)
                == chapter + 2) {
                routeOrder[chapter].push_back(i);
            }
        }

        const qreal columnHeight =
            routeOrder[chapter].size() * kPlotCardHeight
            + (routeOrder[chapter].size() - 1) * kPlotOutcomeGap;
        const qreal outcomeX = cursorX + kPlotCardWidth + kPlotChapterGap;
        qreal outcomeY = centerY - columnHeight / 2.0;
        for (std::size_t i = 0; i < routeOrder[chapter].size(); ++i) {
            const int routeIndex = routeOrder[chapter][i];
            const QPointF position(outcomeX, outcomeY);
            routePositions[chapter].push_back(position);
            addEndingNode(kPlotEndings[chapter][routeIndex], chapter + 1, position);
            outcomeY += kPlotCardHeight + kPlotOutcomeGap;
        }
        cursorX = outcomeX + kPlotCardWidth + kPlotGroupGap;
    }

    chapterPositions[6] = QPointF(cursorX, rowY);
    addChapterNode(6, chapterPositions[6]);

    const bool finalUnlocked = chapterUnlocked[6];
    const qreal branchX = cursorX + kPlotCardWidth + kPlotChapterGap;
    const int battleEndingIndices[] = {4, 1, 0};
    const int peacefulEndingIndices[] = {3, 2};
    const qreal battleColumnHeight = 3 * kPlotCardHeight + 2 * kPlotOutcomeGap;
    const qreal peacefulColumnHeight = 2 * kPlotCardHeight + kPlotOutcomeGap;
    const qreal branchSeparation =
        (battleColumnHeight + peacefulColumnHeight) / 2.0 + kPlotOutcomeGap;
    const qreal battleCenterY = centerY - branchSeparation / 2.0;
    const qreal peacefulCenterY = centerY + branchSeparation / 2.0;
    finalBattleRoot = QPointF(branchX, battleCenterY - kPlotCardHeight / 2.0);
    finalPeacefulRoot = QPointF(branchX, peacefulCenterY - kPlotCardHeight / 2.0);
    PlotNode* battleNode = new PlotNode(
        QStringLiteral("7А"), QStringLiteral("битва"), cardSize,
        finalUnlocked ? kProgressColor : kLockedChapterColor, finalUnlocked,
        finalUnlocked ? QStringLiteral("Начать финал: битва.")
                      : QStringLiteral("Глава закрыта: сначала завершите предыдущую главу."),
        [this]() {
            world_.setBattlePath(true);
            startIteration(7);
        });
    battleNode->setPos(finalBattleRoot);
    scene->addItem(battleNode);

    const qreal finalOutcomeX = branchX + kPlotCardWidth + kPlotChapterGap;
    qreal battleY = battleCenterY - battleColumnHeight / 2.0;
    for (std::size_t i = 0; i < sizeof(battleEndingIndices) / sizeof(battleEndingIndices[0]); ++i) {
        const int routeIndex = battleEndingIndices[i];
        const QPointF position(finalOutcomeX, battleY);
        finalBattlePositions.push_back(position);
        addEndingNode(kPlotEndings[6][routeIndex], 7, position);
        battleY += kPlotCardHeight + kPlotOutcomeGap;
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
    peacefulNode->setPos(finalPeacefulRoot);
    scene->addItem(peacefulNode);

    qreal peacefulY = peacefulCenterY - peacefulColumnHeight / 2.0;
    for (std::size_t i = 0; i < sizeof(peacefulEndingIndices) / sizeof(peacefulEndingIndices[0]); ++i) {
        const int routeIndex = peacefulEndingIndices[i];
        const QPointF position(finalOutcomeX, peacefulY);
        finalPeacefulPositions.push_back(position);
        addEndingNode(kPlotEndings[6][routeIndex], 7, position);
        peacefulY += kPlotCardHeight + kPlotOutcomeGap;
    }

    const QColor branchColor("#777777");
    for (int chapter = 0; chapter < 6; ++chapter) {
        addFanOut(scene, chapterPositions[chapter], routePositions[chapter],
                  chapterPositions[chapter].x() + kPlotCardWidth + 26.0,
                  branchColor);
    }

    const std::vector<QPointF> finalBranches{finalBattleRoot, finalPeacefulRoot};
    addFanOut(scene, chapterPositions[6], finalBranches,
              chapterPositions[6].x() + kPlotCardWidth + 26.0, branchColor);
    addFanOut(scene, finalBattleRoot, finalBattlePositions,
              finalBattleRoot.x() + kPlotCardWidth + 26.0, branchColor);
    addFanOut(scene, finalPeacefulRoot, finalPeacefulPositions,
              finalPeacefulRoot.x() + kPlotCardWidth + 26.0, branchColor);

    for (int chapter = 0; chapter < 6; ++chapter) {
        const int nextIteration = chapter + 2;
        const QPointF nextChapter = chapterPositions[nextIteration - 1];
        for (std::size_t i = 0; i < routeOrder[chapter].size(); ++i) {
            const int routeIndex = routeOrder[chapter][i];
            const PlotEnding& route = kPlotEndings[chapter][routeIndex];
            if (World::nextIterationForEnding(route.id) != nextIteration) {
                continue;
            }
            const QPointF routePosition = routePositions[chapter][i];
            const QPointF from(routePosition.x() + kPlotCardWidth,
                               routePosition.y() + kPlotCardHeight / 2.0);
            const QPointF to(nextChapter.x() - 3.0, centerY);
            const qreal railX = from.x() + (to.x() - from.x()) / 2.0;
            addRoutedArrow(scene,
                           {from, QPointF(railX, from.y()),
                            QPointF(railX, to.y()), to},
                           kProgressColor.border);
        }
    }

    const qreal contentBottom = scene->itemsBoundingRect().bottom() + 20.0;
    scene->setSceneRect(0, 0, finalOutcomeX + kPlotCardWidth + left, contentBottom);
    chapterTree_->resetTransform();
}

QWidget* MainWindow::createGameScreen() {
    QWidget* page = new QWidget;
    QVBoxLayout* layout = new QVBoxLayout(page);
    layout->setContentsMargins(24, 18, 24, 20);
    layout->setSpacing(10);

    QHBoxLayout* header = new QHBoxLayout;
    QPushButton* backButton = makeButton(QStringLiteral("←  Закрыть книгу"), "back");
    header->addWidget(backButton, 0, Qt::AlignLeft);
    header->addStretch();
    layout->addLayout(header);

    sceneTitle_ = makeLabel(QString(), "sectionTitle");
    layout->addWidget(sceneTitle_);

    QWidget* content = new QWidget;
    QHBoxLayout* columns = new QHBoxLayout(content);
    columns->setContentsMargins(0, 0, 0, 0);
    columns->setSpacing(18);

    QFrame* storyPanel = new QFrame;
    storyPanel->setObjectName(QStringLiteral("gamePanel"));
    QVBoxLayout* storyLayout = new QVBoxLayout(storyPanel);
    storyLayout->setContentsMargins(14, 14, 14, 14);
    storyLayout->setSpacing(10);
    sceneArt_ = makeLabel(QString(), "art");
    sceneArt_->setTextFormat(Qt::PlainText);
    sceneArt_->setFont(QFontDatabase::systemFont(QFontDatabase::FixedFont));
    sceneArt_->setAlignment(Qt::AlignCenter);
    sceneArt_->setWordWrap(false);
    QScrollArea* artScroll = new QScrollArea;
    artScroll->setWidgetResizable(true);
    artScroll->setFrameShape(QFrame::NoFrame);
    artScroll->setMinimumHeight(150);
    artScroll->setMaximumHeight(220);
    artScroll->setWidget(sceneArt_);
    storyLayout->addWidget(artScroll);

    sceneText_ = makeLabel(QString(), "story");
    QScrollArea* storyScroll = new QScrollArea;
    storyScroll->setWidgetResizable(true);
    storyScroll->setFrameShape(QFrame::NoFrame);
    storyScroll->setMinimumHeight(150);
    storyScroll->setMaximumHeight(260);
    storyScroll->setWidget(sceneText_);
    storyLayout->addWidget(storyScroll);

    QScrollArea* choicesScroll = new QScrollArea;
    choicesScroll->setWidgetResizable(true);
    choicesScroll->setFrameShape(QFrame::NoFrame);
    choicesScroll->setMinimumHeight(120);
    choicesScroll->setMaximumHeight(230);
    QWidget* choices = new QWidget;
    actionLayout_ = new QVBoxLayout(choices);
    actionLayout_->setContentsMargins(0, 0, 0, 0);
    actionLayout_->setSpacing(8);
    choicesScroll->setWidget(choices);
    storyLayout->addWidget(choicesScroll);
    storyLayout->addStretch(1);

    QWidget* sidebar = new QWidget;
    QVBoxLayout* sidebarLayout = new QVBoxLayout(sidebar);
    sidebarLayout->setContentsMargins(0, 0, 0, 0);
    sidebarLayout->setSpacing(14);

    QFrame* routePanel = new QFrame;
    routePanel->setObjectName(QStringLiteral("sidebarPanel"));
    QVBoxLayout* routeLayout = new QVBoxLayout(routePanel);
    routeLayout->setContentsMargins(12, 14, 12, 12);
    routeLayout->setSpacing(10);
    QLabel* routeTitle = makeLabel(QStringLiteral("Дорога"), "panelLabel");
    routeTitle->setMaximumWidth(160);
    routeTitle->setMaximumHeight(44);
    routeTitle->setWordWrap(false);
    routeLayout->addWidget(routeTitle, 0, Qt::AlignLeft | Qt::AlignTop);
    locationMapLabel_ = makeLabel(QString(), "locationMap");
    locationMapLabel_->setTextFormat(Qt::RichText);
    locationMapLabel_->setAlignment(Qt::AlignLeft | Qt::AlignTop);
    routeLayout->addWidget(locationMapLabel_);
    sidebarLayout->addWidget(routePanel, 0, Qt::AlignTop);

    QFrame* inventoryPanel = new QFrame;
    inventoryPanel->setObjectName(QStringLiteral("sidebarPanel"));
    QVBoxLayout* inventoryLayout = new QVBoxLayout(inventoryPanel);
    inventoryLayout->setContentsMargins(12, 14, 12, 12);
    inventoryLayout->setSpacing(10);
    QLabel* inventoryTitle = makeLabel(QStringLiteral("При себе"), "panelLabel");
    inventoryTitle->setMaximumWidth(160);
    inventoryTitle->setMaximumHeight(44);
    inventoryTitle->setWordWrap(false);
    inventoryLayout->addWidget(inventoryTitle, 0, Qt::AlignLeft | Qt::AlignTop);
    inventoryLabel_ = makeLabel(QString(), "inventory");
    inventoryLabel_->setAlignment(Qt::AlignLeft | Qt::AlignVCenter);
    inventoryLayout->addWidget(inventoryLabel_);
    sidebarLayout->addWidget(inventoryPanel, 0, Qt::AlignTop);
    sidebarLayout->addStretch(1);

    columns->addWidget(storyPanel, 7, Qt::AlignTop);
    columns->addWidget(sidebar, 3, Qt::AlignTop);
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
    world_.setResumeIteration(iteration);
    if (!world_.save()) {
        QMessageBox::warning(this, QStringLiteral("Сохранение не удалось"),
                             QStringLiteral("Не удалось сохранить текущую главу."));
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
        if (scene->type == "gate_sit") {
            nextId = world_.closedWindow() && world_.orcsGuarding()
                ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_books") {
            nextId = world_.libraryBooksRead() >= 3 ? scene->ok_next : scene->fail_next;
            continue;
        }
        if (scene->type == "gate_all_books") {
            nextId = world_.hasReadAllBooks() ? scene->ok_next : scene->fail_next;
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
    const bool isHero = role_ && role_->getName() == "Герой";
    const bool isWizard = role_ && role_->getName() == "Колдун";
    if (isHero || isWizard) {
        const QPixmap& portrait = isHero ? heroPortrait() : wizardPortrait();
        if (portrait.isNull()) {
            sceneArt_->setPixmap(QPixmap());
            sceneArt_->setText(
                isHero ? QStringLiteral("Не удалось загрузить изображение героя.")
                       : QStringLiteral("Не удалось загрузить изображение колдуна."));
        } else {
            sceneArt_->setPixmap(
                portrait.scaled(128, 128, Qt::KeepAspectRatio, Qt::FastTransformation));
        }
    } else {
        sceneArt_->clear();
    }
    sceneArt_->setVisible(isHero || isWizard);
    if (role_ && !scene.location.empty()) {
        locationMapLabel_->setText(
            renderLocationMap(scene, role_->getName() == "Герой", currentIteration_,
                              world_.getBattlePath()));
        locationMapLabel_->setVisible(true);
    } else {
        locationMapLabel_->clear();
        locationMapLabel_->setVisible(false);
    }
    QString storyText = fromUtf8(scene.text);
    if (scene.id == "library" && currentIteration_ >= 6) {
        storyText += QStringLiteral("\n\nИзучено книг: %1 из 3.")
                         .arg(world_.libraryBooksRead());
    }
    sceneText_->setText(storyText);
    updateInventory();

    while (QLayoutItem* item = actionLayout_->takeAt(0)) {
        delete item->widget();
        delete item;
    }
    for (std::size_t i = 0; i < scene.actions.size(); ++i) {
        const QString actionLabel = QStringLiteral("%1   %2")
                                       .arg(static_cast<int>(i + 1))
                                       .arg(fromUtf8(scene.actions[i].label));
        QPushButton* actionButton = makeButton(actionLabel, "choice");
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
    if (action.id == "dial_number") {
        bool accepted = false;
        const QString number = QInputDialog::getText(
            this, QStringLiteral("Магофон"), QStringLiteral("Введи номер из книги звонков:"),
            QLineEdit::Normal, QString(), &accepted);
        if (!accepted) {
            return;
        }
        advanceToScene(Villain::isOrcPhoneNumber(number.trimmed().toStdString())
                           ? "orc_call_1" : "phone_no_answer");
        return;
    }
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
    const int nextIteration = World::nextIterationForEnding(endingId);
    if (nextIteration > currentIteration_) {
        world_.setResumeIteration(nextIteration);
    }
    if (!world_.save()) {
        QMessageBox::warning(this, QStringLiteral("Сохранение не удалось"),
                             QStringLiteral("Концовка достигнута, но прогресс не удалось сохранить."));
    }

    QString ending = fromUtf8(book_.loadEnding(endingId));
    const bool won = role_ && role_->checkWinCondition();
    QString title = won ? QStringLiteral("Успех") : QStringLiteral("Концовка");
    const int firstLineEnd = ending.indexOf(QLatin1Char('\n'));
    const QString endingPrefix = QStringLiteral("Концовка:");
    if (firstLineEnd >= 0
        && ending.left(firstLineEnd).trimmed().startsWith(endingPrefix)) {
        const QString endingName =
            ending.left(firstLineEnd).trimmed().mid(endingPrefix.size()).trimmed();
        title = won ? QStringLiteral("Успех — %1").arg(endingName) : endingName;
        ending = ending.mid(firstLineEnd + 1).trimmed();
    }
    endingTitle_->setText(title);
    const char* artworkFile = endingArtworkFile(endingId);
    if (artworkFile) {
        const QPixmap artwork(QString::fromStdString(
            gameDataFile(std::string("images/endings/") + artworkFile)));
        if (artwork.isNull()) {
            endingArt_->setPixmap(QPixmap());
            endingArt_->setText(QStringLiteral("Иллюстрация не найдена"));
        } else {
            endingArt_->setPixmap(artwork.scaled(
                320, 180, Qt::KeepAspectRatio, Qt::SmoothTransformation));
        }
    } else {
        endingArt_->setPixmap(QPixmap());
        endingArt_->setText(QStringLiteral("Для этой концовки нет иллюстрации"));
    }
    endingText_->setText(ending);
    refreshProgress();
    screens_->setCurrentWidget(endingScreen_);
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
            "Стол завален свитками, чертежами и недопитым чаем."));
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
        castleStatus_->setText(QStringLiteral("В котлах давно остыли последние угли."));
    } else if (objectId == "vials") {
        castleStatus_->setText(QStringLiteral("Склянки пусты, на стекле остались следы трав."));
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
    if (world_.hasSword()) {
        items << QStringLiteral("Меч");
    }
    if (world_.hasArmor()) {
        items << QStringLiteral("Броня");
    }
    if (world_.hasCoinPouch()) {
        items << QStringLiteral("Мешок с 50 монетами");
    }
    inventoryLabel_->setText(items.isEmpty()
        ? QStringLiteral("Пока пусто.")
        : items.join(QStringLiteral("   •   ")));
}

void MainWindow::refreshProgress() {
    if (playButton_) {
        const int iteration = world_.resumeIteration();
        playButton_->setText(iteration > 0
                                 ? QStringLiteral("Продолжить: глава %1").arg(iteration)
                                 : QStringLiteral("Сломать печать"));
    }
    if (progressLabel_) {
        progressLabel_->setText(
            QStringLiteral("Открыто глав: %1 из 7    ·    Пройдено концовок: %2")
                .arg(world_.unlockedIteration())
                .arg(static_cast<int>(world_.completedEndings().size())));
    }
    rebuildChapterTree();
}
