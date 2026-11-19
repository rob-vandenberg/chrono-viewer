// SPDX-License-Identifier: AGPL-3.0-only
//
// Chrono Viewer, a picture viewer.
// Copyright (C) 2026 Rob Vandenberg <RobVandenberg64@gmail.com>
//
// This program is free software: you can redistribute it and/or modify it
// under the terms of the GNU Affero General Public License version 3 as
// published by the Free Software Foundation.
//
// This program is distributed in the hope that it will be useful, but
// WITHOUT ANY WARRANTY; without even the implied warranty of
// MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE. See the GNU Affero
// General Public License for more details.
//
// You should have received a copy of the GNU Affero General Public License
// along with this program. If not, see <https://www.gnu.org/licenses/>.

#include "slideshow.h"
#include "slideshow_layers.h"
#include "slideshow_settings.h"
#include "slide_fit.h"

#include <cmath>

#include <QImage>
#include <QPainter>
#include <QSignalSpy>
#include <QTest>

// --- Version ------------------------------------------------------------
// test_slideshow.cpp 1.0.4

// --- Version history ----------------------------------------------------
// v1.0.4: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.3: An Intelligent slide with bars above and below stands in the middle
// v1.0.2: The slideshow's background color and its four fit modes
// v1.0.1: Paused, a pause mark stands over the picture, and no words are said
// v1.0.0: Initial release

namespace {

QPixmap aPlain(const QColor &colour)
{
    QPixmap plain(100, 50);
    plain.fill(colour);
    return plain;
}

// One moment of a transition, drawn into a picture of its own.
QImage aMoment(Transition kind, qreal along)
{
    QImage drawn(100, 50, QImage::Format_RGB32);
    drawn.fill(Qt::green);
    QPainter painter(&drawn);
    drawTheTransition(painter, QRect(0, 0, 100, 50), aPlain(Qt::red), aPlain(Qt::blue), kind, along, 7);
    return drawn;
}

} // namespace

class TestSlideshow : public QObject
{
    Q_OBJECT

private slots:
    void initTestCase();
    void the_clock_runs_pauses_resumes_and_stops();
    void no_time_passes_while_the_next_picture_is_on_its_way();
    void a_paused_slideshow_does_not_move_on();
    void every_transition_begins_at_the_old_picture_and_ends_at_the_new();
    void the_transitions_go_between_the_two_on_the_way();
    void random_chooses_among_the_ten_others();
    void the_names_in_the_settings_file_go_both_ways();
    void texts_that_share_a_place_stand_one_under_the_other();
    void a_text_not_shown_or_empty_takes_no_room();
    void the_texts_stand_above_the_strip();
    void the_screen_is_held_awake_and_let_go();
    void the_pause_mark_stands_centred_at_two_thirds_while_paused();
    void cover_contain_and_fill_stand_as_the_card_has_them();
    void a_text_and_the_pause_mark_are_drawn_at_their_opacity();
    void intelligent_splits_zoom_and_stretch_evenly_where_it_can();
    void intelligent_falls_back_to_contain_where_a_bar_would_stay();
};

void TestSlideshow::initTestCase()
{
    // **A test never touches the machine it runs on** (OR-11).
    KeepAwake::neverTellTheSystem(true);
}

void TestSlideshow::the_clock_runs_pauses_resumes_and_stops()
{
    Slideshow clock;
    QCOMPARE(clock.state(), Slideshow::State::Off);
    QCOMPARE(clock.secondsLeft(), -1);

    clock.start(5000);
    QCOMPARE(clock.state(), Slideshow::State::Running);
    QCOMPARE(clock.secondsLeft(), 5);

    clock.pause();
    QCOMPARE(clock.state(), Slideshow::State::Paused);
    QVERIFY(clock.isOn());
    const int pausedAt = clock.secondsLeft();
    QVERIFY(pausedAt >= 1 && pausedAt <= 5);

    clock.resume();
    QCOMPARE(clock.state(), Slideshow::State::Running);

    QSignalSpy up(&clock, &Slideshow::timeIsUp);
    clock.theTimeIsUpNow();
    QCOMPARE(up.count(), 1);

    clock.stop();
    QCOMPARE(clock.state(), Slideshow::State::Off);
    QVERIFY(!clock.isOn());
    QCOMPARE(clock.secondsLeft(), -1);
    clock.theTimeIsUpNow();
    QCOMPARE(up.count(), 1);
}

void TestSlideshow::no_time_passes_while_the_next_picture_is_on_its_way()
{
    // **The time starts when the picture is on the screen** (10.7.4).
    Slideshow clock;
    QSignalSpy said(&clock, &Slideshow::secondsLeftChanged);
    clock.start(3000);
    clock.waitForThePicture();
    QVERIFY(clock.isWaitingForThePicture());
    QCOMPARE(clock.secondsLeft(), -1);
    QCOMPARE(said.last().at(0).toInt(), -1);

    clock.startTheTimeAgain();
    QVERIFY(!clock.isWaitingForThePicture());
    QCOMPARE(clock.secondsLeft(), 3);
    QCOMPARE(said.last().at(0).toInt(), 3);
}

void TestSlideshow::a_paused_slideshow_does_not_move_on()
{
    Slideshow clock;
    QSignalSpy up(&clock, &Slideshow::timeIsUp);
    clock.start(4000);
    clock.pause();
    clock.theTimeIsUpNow();
    QCOMPARE(up.count(), 0);

    // A picture reached by hand while paused starts its time whole, and
    // still waits.
    clock.startTheTimeAgain();
    QCOMPARE(clock.state(), Slideshow::State::Paused);
    QCOMPARE(clock.secondsLeft(), 4);
}

void TestSlideshow::every_transition_begins_at_the_old_picture_and_ends_at_the_new()
{
    for (const Transition kind : everyTransition()) {
        const QImage atTheStart = aMoment(kind, 0.0);
        const QImage atTheEnd = aMoment(kind, 1.0);
        for (const QPoint point : {QPoint(2, 2), QPoint(50, 25), QPoint(97, 47)}) {
            QCOMPARE(QColor(atTheStart.pixel(point)), QColor(Qt::red));
            QCOMPARE(QColor(atTheEnd.pixel(point)), QColor(Qt::blue));
        }
    }
}

void TestSlideshow::the_transitions_go_between_the_two_on_the_way()
{
    // Halfway, a fade is both, a fade through black is black, and a push
    // has the old picture on the left and the new one on the right.
    const QColor fade(aMoment(Transition::Fade, 0.5).pixel(50, 25));
    QVERIFY(fade.red() > 60 && fade.blue() > 60);
    const QColor black(aMoment(Transition::FadeThroughBlack, 0.5).pixel(50, 25));
    QVERIFY(black.red() < 10 && black.blue() < 10);
    const QImage push = aMoment(Transition::Push, 0.5);
    QCOMPARE(QColor(push.pixel(10, 25)), QColor(Qt::red));
    QCOMPARE(QColor(push.pixel(90, 25)), QColor(Qt::blue));
    const QImage wipe = aMoment(Transition::Wipe, 0.5);
    QCOMPARE(QColor(wipe.pixel(10, 25)), QColor(Qt::blue));
    QCOMPARE(QColor(wipe.pixel(90, 25)), QColor(Qt::red));
    const QImage circle = aMoment(Transition::Circle, 0.5);
    QCOMPARE(QColor(circle.pixel(50, 25)), QColor(Qt::blue));
    QCOMPARE(QColor(circle.pixel(1, 1)), QColor(Qt::red));
}

void TestSlideshow::random_chooses_among_the_ten_others()
{
    const QList<Transition> &ten = theTransitionsRandomChoosesFrom();
    QCOMPARE(ten.size(), 10);
    QVERIFY(!ten.contains(Transition::None));
    QVERIFY(!ten.contains(Transition::Random));
    QCOMPARE(everyTransition().size(), 12);
}

void TestSlideshow::the_names_in_the_settings_file_go_both_ways()
{
    for (const Transition kind : everyTransition()) {
        Transition back = Transition::None;
        QVERIFY(transitionFromName(nameOfTransition(kind), &back));
        QCOMPARE(back, kind);
    }
    for (const Corner corner : {Corner::TopLeft, Corner::TopCenter, Corner::TopRight, Corner::BottomLeft,
                                Corner::BottomCenter, Corner::BottomRight}) {
        Corner back = Corner::TopLeft;
        QVERIFY(cornerFromName(nameOfCorner(corner), &back));
        QCOMPARE(back, corner);
    }
    Corner untouched = Corner::BottomRight;
    QVERIFY(!cornerFromName(QStringLiteral("middle"), &untouched));
    QCOMPARE(untouched, Corner::BottomRight);
}

void TestSlideshow::texts_that_share_a_place_stand_one_under_the_other()
{
    // **The file name above the details, and the countdown below them both**
    // (10.7.8.4), at the bottom and at the top alike.
    SlideshowTexts texts;
    texts.resize(800, 600);
    SlideshowSettings settings;
    for (TextLook *look : {&settings.fileName, &settings.details, &settings.countdown}) {
        look->shown = true;
        look->corner = Corner::BottomLeft;
    }
    texts.setTheLooks(settings);
    texts.setTheWords(SlideshowTexts::Which::FileName, QStringLiteral("a.jpg"));
    texts.setTheWords(SlideshowTexts::Which::Details, QStringLiteral("Canon EOS R5 · ISO 400"));
    texts.setTheWords(SlideshowTexts::Which::Countdown, QStringLiteral("5"));

    const QRect name = texts.whereItStands(SlideshowTexts::Which::FileName);
    const QRect details = texts.whereItStands(SlideshowTexts::Which::Details);
    const QRect countdown = texts.whereItStands(SlideshowTexts::Which::Countdown);
    QCOMPARE(name.bottom() + 1, details.top());
    QCOMPARE(details.bottom() + 1, countdown.top());
    QCOMPARE(countdown.bottom(), 600 - 16 - 1);
    QCOMPARE(name.left(), 16);

    for (TextLook *look : {&settings.fileName, &settings.details, &settings.countdown})
        look->corner = Corner::TopRight;
    texts.setTheLooks(settings);
    QCOMPARE(texts.whereItStands(SlideshowTexts::Which::FileName).top(), 16);
    QVERIFY(texts.whereItStands(SlideshowTexts::Which::FileName).bottom()
            < texts.whereItStands(SlideshowTexts::Which::Details).top());
    QCOMPARE(texts.whereItStands(SlideshowTexts::Which::Countdown).right(), 800 - 16 - 1);

    settings.countdown.corner = Corner::BottomCenter;
    texts.setTheLooks(settings);
    const QRect alone = texts.whereItStands(SlideshowTexts::Which::Countdown);
    QVERIFY(qAbs(alone.center().x() - 400) <= 1);
}

void TestSlideshow::a_text_not_shown_or_empty_takes_no_room()
{
    SlideshowTexts texts;
    texts.resize(800, 600);
    SlideshowSettings settings;
    settings.fileName.shown = true;
    settings.fileName.corner = Corner::TopLeft;
    settings.details.shown = true;
    settings.details.corner = Corner::TopLeft;
    texts.setTheLooks(settings);
    texts.setTheWords(SlideshowTexts::Which::Details, QStringLiteral("ISO 100"));

    // No file name to show: the details take the top.
    QVERIFY(texts.whereItStands(SlideshowTexts::Which::FileName).isNull());
    QCOMPARE(texts.whereItStands(SlideshowTexts::Which::Details).top(), 16);
    QVERIFY(texts.whereItStands(SlideshowTexts::Which::Countdown).isNull());

    // A line too long for the screen is cut, never wider than it.
    texts.setTheWords(SlideshowTexts::Which::Details, QString(2000, QLatin1Char('x')));
    QVERIFY(texts.whereItStands(SlideshowTexts::Which::Details).width() <= 800 - 32);
}

void TestSlideshow::the_texts_stand_above_the_strip()
{
    SlideshowTexts texts;
    texts.resize(800, 600);
    SlideshowSettings settings;
    settings.countdown.shown = true;
    settings.countdown.corner = Corner::BottomRight;
    texts.setTheLooks(settings);
    texts.setTheWords(SlideshowTexts::Which::Countdown, QStringLiteral("9"));
    texts.setRoomTakenAtTheBottom(120);
    QCOMPARE(texts.whereItStands(SlideshowTexts::Which::Countdown).bottom(), 600 - 16 - 120 - 1);
}

void TestSlideshow::the_screen_is_held_awake_and_let_go()
{
    KeepAwake awake;
    QVERIFY(!awake.isHeld());
    awake.hold();
    QVERIFY(awake.isHeld());
    awake.hold();
    QVERIFY(awake.isHeld());
    awake.letGo();
    QVERIFY(!awake.isHeld());
}

void TestSlideshow::the_pause_mark_stands_centred_at_two_thirds_while_paused()
{
    // **150 points across, centred across the picture at two thirds of its
    // height, only while paused** (10.7.2).
    SlideshowTexts texts;
    texts.resize(900, 600);
    QVERIFY(!texts.thePauseMarkIsShown());
    QVERIFY(texts.whereThePauseMarkStands().isNull());

    texts.setPaused(true);
    QVERIFY(texts.thePauseMarkIsShown());
    const QRect mark = texts.whereThePauseMarkStands();
    QCOMPARE(mark.width(), 150);
    QCOMPARE(mark.height(), 150);
    QVERIFY(qAbs(mark.center().x() - 450) <= 1);
    QVERIFY(qAbs(mark.center().y() - 400) <= 1);

    // White see-through at its edge, black in its bars.
    QImage drawn(900, 600, QImage::Format_RGB32);
    drawn.fill(Qt::red);
    texts.render(&drawn, QPoint(), QRegion(), QWidget::RenderFlags());
    const QColor rim(drawn.pixel(mark.center().x(), mark.top() + 8));
    QVERIFY(rim.green() > 150 && rim.red() == 255);
    const QColor bar(drawn.pixel(mark.center().x() - 15, mark.center().y()));
    QCOMPARE(bar, QColor(Qt::black));

    texts.setPaused(false);
    QVERIFY(texts.whereThePauseMarkStands().isNull());
}

namespace {

bool near(const QRectF &got, const QRectF &expected)
{
    return qAbs(got.left() - expected.left()) < 0.01 && qAbs(got.top() - expected.top()) < 0.01
           && qAbs(got.width() - expected.width()) < 0.01 && qAbs(got.height() - expected.height()) < 0.01;
}

SlideFit aFit(FitMode mode)
{
    SlideFit fit;
    fit.mode = mode;
    return fit;
}

} // namespace

void TestSlideshow::a_text_and_the_pause_mark_are_drawn_at_their_opacity()
{
    // **An opacity covers the whole text, and the whole pause mark**
    // (10.7.2, 10.7.8): at 50% a white letter on black is half white, and
    // the pause mark's black bar on red is half red.
    SlideshowTexts texts;
    texts.resize(600, 400);
    SlideshowSettings settings;
    settings.fileName.shown = true;
    settings.fileName.corner = Corner::TopLeft;
    settings.fileName.pointSize = 40;
    settings.fileName.weight = QFont::Black;
    settings.fileName.shadow = false;
    texts.setTheWords(SlideshowTexts::Which::FileName, QStringLiteral("MMMM"));

    const auto theBrightest = [&](int opacity) {
        settings.fileName.opacity = opacity;
        texts.setTheLooks(settings);
        QImage drawn(600, 400, QImage::Format_RGB32);
        drawn.fill(Qt::black);
        texts.render(&drawn, QPoint(), QRegion(), QWidget::RenderFlags());
        const QRect where = texts.whereItStands(SlideshowTexts::Which::FileName);
        int brightest = 0;
        for (int y = where.top(); y <= where.bottom(); ++y) {
            for (int x = where.left(); x <= where.right(); ++x)
                brightest = qMax(brightest, qRed(drawn.pixel(x, y)));
        }
        return brightest;
    };
    QCOMPARE(theBrightest(100), 255);

    // **A fainter text keeps its shape**: at 144 points with its shadow and
    // outline, what is drawn at 50% reaches as far as at 100% on every side;
    // a layer too small would cut the shadow off straight.
    settings.fileName.pointSize = 144;
    settings.fileName.shadow = true;
    settings.fileName.outline = true;
    texts.resize(1400, 400);
    texts.setTheWords(SlideshowTexts::Which::FileName, QStringLiteral("MW"));
    const auto reaches = [&](int opacity) {
        settings.fileName.opacity = opacity;
        texts.setTheLooks(settings);
        QImage drawn(1400, 400, QImage::Format_RGB32);
        drawn.fill(Qt::red);
        texts.render(&drawn, QPoint(), QRegion(), QWidget::RenderFlags());
        QRect reached;
        for (int y = 0; y < drawn.height(); ++y) {
            for (int x = 0; x < drawn.width(); ++x) {
                const QColor here(drawn.pixel(x, y));
                if (qAbs(here.red() - 255) + here.green() + here.blue() > 24)
                    reached |= QRect(x, y, 1, 1);
            }
        }
        return reached;
    };
    const QRect atFull = reaches(100);
    const QRect atHalf = reaches(50);
    QVERIFY(qAbs(atFull.left() - atHalf.left()) <= 1 && qAbs(atFull.top() - atHalf.top()) <= 1);
    QVERIFY(qAbs(atFull.right() - atHalf.right()) <= 1 && qAbs(atFull.bottom() - atHalf.bottom()) <= 1);
    settings.fileName.pointSize = 40;
    settings.fileName.shadow = false;
    settings.fileName.outline = false;
    texts.resize(600, 400);
    texts.setTheWords(SlideshowTexts::Which::FileName, QStringLiteral("MMMM"));
    QVERIFY(qAbs(theBrightest(50) - 128) <= 2);
    QCOMPARE(theBrightest(0), 0);

    const auto theBar = [&](int opacity) {
        settings.pauseMarkOpacity = opacity;
        texts.setTheLooks(settings);
        texts.setPaused(true);
        QImage drawn(600, 400, QImage::Format_RGB32);
        drawn.fill(Qt::red);
        texts.render(&drawn, QPoint(), QRegion(), QWidget::RenderFlags());
        const QRect mark = texts.whereThePauseMarkStands();
        return QColor(drawn.pixel(mark.center().x() - 15, mark.center().y()));
    };
    QCOMPARE(theBar(100), QColor(Qt::black));
    const QColor half = theBar(50);
    QVERIFY(qAbs(half.red() - 128) <= 2 && half.green() == 0 && half.blue() == 0);
}

void TestSlideshow::cover_contain_and_fill_stand_as_the_card_has_them()
{
    // A square picture on a screen of 1600 by 900 (10.7.9).
    const QSizeF screen(1600, 900);
    const QSizeF square(1000, 1000);
    QVERIFY(near(whereTheSlideStands(square, screen, aFit(FitMode::Contain)), QRectF(350, 0, 900, 900)));
    QVERIFY(near(whereTheSlideStands(square, screen, aFit(FitMode::Cover)), QRectF(0, -350, 1600, 1600)));
    QVERIFY(near(whereTheSlideStands(square, screen, aFit(FitMode::Fill)), QRectF(0, 0, 1600, 900)));
    QVERIFY(whereTheSlideStands(QSizeF(), screen, aFit(FitMode::Contain)).isNull());
    QVERIFY(whereTheSlideStands(square, QSizeF(), aFit(FitMode::Cover)).isNull());
}

void TestSlideshow::intelligent_splits_zoom_and_stretch_evenly_where_it_can()
{
    const QSizeF screen(1600, 900);
    const SlideFit intelligent = aFit(FitMode::Intelligent);

    // 4:3 on 16:9: the shapes are 4/3 apart, and the even split, 1.1547 for
    // each, is within the 20% stretch. Contained, it is 1200 by 900; zoomed,
    // 1385.6 by 1039.2; the width, its short side, stretched to 1600. The
    // anchor at 33% puts the crop 0.33 × (900 − 1039.23) from the top.
    const double even = std::sqrt(4.0 / 3.0);
    QVERIFY(near(whereTheSlideStands(QSizeF(1200, 900), screen, intelligent),
                 QRectF(0, 0.33 * (900 - 900 * even), 1600, 900 * even)));

    // Shapes that already match are simply contained.
    QVERIFY(near(whereTheSlideStands(QSizeF(1920, 1080), screen, intelligent), QRectF(0, 0, 1600, 900)));

    // Anchored in the middle, the crop is shared evenly.
    SlideFit middle = intelligent;
    middle.anchor = 50;
    const QRectF centred = whereTheSlideStands(QSizeF(1200, 900), screen, middle);
    QVERIFY(qAbs(centred.center().y() - 450) < 0.01);
}

void TestSlideshow::intelligent_falls_back_to_contain_where_a_bar_would_stay()
{
    // A portrait picture on a landscape screen is 3.16 apart: stretched to
    // its 20% and zoomed to its 40%, it is still 47% short, and with no gap
    // allowed it is contained.
    const QSizeF screen(1600, 900);
    const QSizeF portrait(900, 1600);
    QVERIFY(near(whereTheSlideStands(portrait, screen, aFit(FitMode::Intelligent)),
                 QRectF((1600 - 506.25) / 2, 0, 506.25, 900)));

    // **A picture that falls back with bars above and below stands in the
    // middle**, with equal bars (10.7.9.4): a landscape picture on a portrait
    // screen is contained to 900 by 506.25, 546.875 from the top.
    QVERIFY(near(whereTheSlideStands(QSizeF(1600, 900), QSizeF(900, 1600), aFit(FitMode::Intelligent)),
                 QRectF(0, 546.875, 900, 506.25)));

    // With half of it allowed to stay a bar, it is zoomed by 1.4 and its
    // width stretched by 1.2: 850.5 by 1260, anchored at 33%.
    SlideFit allowing = aFit(FitMode::Intelligent);
    allowing.maxGap = 50;
    QVERIFY(near(whereTheSlideStands(portrait, screen, allowing),
                 QRectF((1600 - 850.5) / 2, 0.33 * (900 - 1260), 850.5, 1260)));

    // With no stretch allowed at all, the zoom does it alone where it can.
    SlideFit zoomAlone = aFit(FitMode::Intelligent);
    zoomAlone.maxStretch = 0;
    const QRectF zoomed = whereTheSlideStands(QSizeF(1200, 900), screen, zoomAlone);
    QVERIFY(qAbs(zoomed.width() / zoomed.height() - 1200.0 / 900.0) < 0.001);
    QVERIFY(qAbs(zoomed.width() - 1600) < 0.01);
}

QTEST_MAIN(TestSlideshow)

#include "test_slideshow.moc"
