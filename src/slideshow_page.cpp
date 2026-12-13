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

#include "slideshow_page.h"

#include "language_switch.h"
#include "scaled_sizes.h"

#include <QAbstractButton>
#include <QCoreApplication>
#include <QGroupBox>

#include <QCheckBox>
#include <QColorDialog>
#include <QComboBox>
#include <QDoubleSpinBox>
#include <QFontDatabase>
#include <QFormLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QPixmap>
#include <QPushButton>
#include <QSpinBox>
#include <QVBoxLayout>

// --- Version ------------------------------------------------------------
// slideshow_page.cpp 2.0.74

// --- Version history ----------------------------------------------------
// v2.0.74: A page of framed groups; every change said at once
// v1.0.2: Opacity for the three texts and the pause mark; the fit fields inside a border
// v1.0.1: The slideshow's background color and its four fit modes
// v1.0.0: Initial release

using chrono_viewer::showTranslated;

namespace {

QString inTheLanguageInUse(const char *words)
{
    return QCoreApplication::translate("SlideshowPage", words);
}

// A lasting text, said again in whatever language is chosen next (13.3).
void said(QLabel *label, const char *words)
{
    showTranslated(label, [label, words] { label->setText(inTheLanguageInUse(words)); });
}

void said(QAbstractButton *button, const char *words)
{
    showTranslated(button, [button, words] { button->setText(inTheLanguageInUse(words)); });
}

void said(QGroupBox *box, const char *words)
{
    showTranslated(box, [box, words] { box->setTitle(inTheLanguageInUse(words)); });
}

void sayItem(QComboBox *box, int index, const char *words)
{
    showTranslated(box, [box, index, words] { box->setItemText(index, inTheLanguageInUse(words)); });
}

void anItem(QComboBox *box, const char *words, int value)
{
    box->addItem(QString(), value);
    sayItem(box, box->count() - 1, words);
}

QLabel *aRowCalled(QWidget *parent, const char *words)
{
    auto *called = new QLabel(parent);
    said(called, words);
    return called;
}

// A field that keeps its own width, with the rest of its row left empty.
QHBoxLayout *onItsOwn(QWidget *field)
{
    auto *row = new QHBoxLayout;
    row->addWidget(field);
    row->addStretch(1);
    return row;
}

void choose(QComboBox *box, int value)
{
    const int at = box->findData(value);
    box->setCurrentIndex(at < 0 ? 0 : at);
}

} // namespace

// --- TextLookBox -------------------------------------------------------------

TextLookBox::TextLookBox(const char *title, const QString &name, QWidget *parent)
    : QWidget(parent)
{
    setObjectName(name);

    // **Its own tick says whether the text is shown at all**, and greys
    // what is below it while it is not.
    auto *oneUnderTheOther = new QVBoxLayout(this);
    oneUnderTheOther->setContentsMargins(0, 0, 0, 0);
    chrono_viewer::setScaledSpacing(oneUnderTheOther, settings_spacing::kBetweenControls);
    m_shown = new QCheckBox(this);
    m_shown->setObjectName(name + QStringLiteral("_shown"));
    said(m_shown, title);
    oneUnderTheOther->addWidget(m_shown);
    auto *rest = new QWidget(this);
    oneUnderTheOther->addWidget(rest);
    connect(m_shown, &QCheckBox::toggled, rest, &QWidget::setEnabled);
    rest->setEnabled(false);

    auto *rows = new QFormLayout(rest);
    rows->setContentsMargins(0, 0, 0, 0);

    m_corner = new QComboBox(this);
    m_corner->setObjectName(name + QStringLiteral("_corner"));
    anItem(m_corner, QT_TR_NOOP("Top left"), int(Corner::TopLeft));
    anItem(m_corner, QT_TR_NOOP("Top center"), int(Corner::TopCenter));
    anItem(m_corner, QT_TR_NOOP("Top right"), int(Corner::TopRight));
    anItem(m_corner, QT_TR_NOOP("Bottom left"), int(Corner::BottomLeft));
    anItem(m_corner, QT_TR_NOOP("Bottom center"), int(Corner::BottomCenter));
    anItem(m_corner, QT_TR_NOOP("Bottom right"), int(Corner::BottomRight));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Position")), onItsOwn(m_corner));

    // **The typeface**: the program's own first, then every one this machine
    // has. A typeface the machine no longer has is drawn in the nearest one
    // the system offers.
    m_typeface = new QComboBox(this);
    m_typeface->setObjectName(name + QStringLiteral("_typeface"));
    m_typeface->addItem(QString(), QString());
    sayItem(m_typeface, 0, QT_TR_NOOP("The program's own"));
    for (const QString &family : QFontDatabase::families())
        m_typeface->addItem(family, family);
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Typeface")), onItsOwn(m_typeface));

    m_colour = new QPushButton(this);
    m_colour->setObjectName(name + QStringLiteral("_colour"));
    connect(m_colour, &QPushButton::clicked, this, &TextLookBox::pickAColour);
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Color")), onItsOwn(m_colour));

    m_size = new QSpinBox(this);
    m_size->setObjectName(name + QStringLiteral("_size"));
    m_size->setRange(SlideshowSettings::kSmallestPoints, SlideshowSettings::kLargestPoints);
    m_size->setSuffix(QStringLiteral(" pt"));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Size")), onItsOwn(m_size));

    m_weight = new QComboBox(this);
    m_weight->setObjectName(name + QStringLiteral("_weight"));
    static const char *const weights[] = {QT_TR_NOOP("Light"), QT_TR_NOOP("Regular"), QT_TR_NOOP("Medium"),
                                          QT_TR_NOOP("Semibold"), QT_TR_NOOP("Bold"), QT_TR_NOOP("Black")};
    for (int at = 0; at < theWeightsOffered().size(); ++at)
        anItem(m_weight, weights[at], theWeightsOffered().at(at));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Weight")), onItsOwn(m_weight));

    // **How strongly it is drawn**, its shadow and outline with it (10.7.8).
    m_opacity = new QSpinBox(this);
    m_opacity->setObjectName(name + QStringLiteral("_opacity"));
    m_opacity->setRange(0, 100);
    m_opacity->setSuffix(QStringLiteral(" %"));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Opacity")), onItsOwn(m_opacity));

    m_shadow = new QCheckBox(this);
    m_shadow->setObjectName(name + QStringLiteral("_shadow"));
    said(m_shadow, QT_TR_NOOP("Shadow"));
    m_outline = new QCheckBox(this);
    m_outline->setObjectName(name + QStringLiteral("_outline"));
    said(m_outline, QT_TR_NOOP("Outline"));
    auto *both = new QHBoxLayout;
    both->addWidget(m_shadow);
    both->addWidget(m_outline);
    both->addStretch(1);
    rows->addRow(QString(), both);

    showTheColour();
}

bool TextLookBox::isChecked() const
{
    return m_shown->isChecked();
}

void TextLookBox::setChecked(bool shown)
{
    m_shown->setChecked(shown);
}

void TextLookBox::showTheLook(const TextLook &look)
{
    setChecked(look.shown);
    choose(m_corner, int(look.corner));
    const int typeface = m_typeface->findData(look.typeface);
    if (typeface >= 0) {
        m_typeface->setCurrentIndex(typeface);
    } else {
        // A typeface this machine does not have is kept as it was chosen.
        m_typeface->addItem(look.typeface, look.typeface);
        m_typeface->setCurrentIndex(m_typeface->count() - 1);
    }
    m_size->setValue(look.pointSize);
    choose(m_weight, look.weight);
    m_shadow->setChecked(look.shadow);
    m_outline->setChecked(look.outline);
    m_opacity->setValue(look.opacity);
    setTheColour(look.colour);
}

TextLook TextLookBox::theLookNow() const
{
    TextLook look;
    look.shown = isChecked();
    look.corner = Corner(m_corner->currentData().toInt());
    look.typeface = m_typeface->currentData().toString();
    look.colour = m_colourChosen;
    look.pointSize = m_size->value();
    look.weight = m_weight->currentData().toInt();
    look.shadow = m_shadow->isChecked();
    look.outline = m_outline->isChecked();
    look.opacity = m_opacity->value();
    return look;
}

void TextLookBox::setTheColour(const QColor &colour)
{
    if (!colour.isValid())
        return;
    m_colourChosen = colour;
    showTheColour();
    emit colourChosen();
}

void TextLookBox::pickAColour()
{
    const QColor chosen = QColorDialog::getColor(m_colourChosen, this, QString(),
                                                 QColorDialog::DontUseNativeDialog);
    setTheColour(chosen);
}

void TextLookBox::showTheColour()
{
    // **The colour itself**, as a swatch on the button: a colour is seen,
    // not read.
    const int high = fontMetrics().height();
    QPixmap swatch(high * 3, high);
    swatch.fill(m_colourChosen);
    m_colour->setIconSize(swatch.size());
    m_colour->setIcon(QIcon(swatch));
}

// --- SlideshowPage -----------------------------------------------------------

SlideshowPage::SlideshowPage(QWidget *parent)
    : SettingsPage(parent)
{
    setObjectName(QStringLiteral("the_slideshow_page"));
    // **A column of groups, each a heading with its frame**
    // (application-requirements.md, section 4).
    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Slides"));
    auto *rows = new QFormLayout;
    rows->setContentsMargins(0, 0, 0, 0);
    this->rows()->addLayout(rows);

    m_seconds = new QSpinBox(this);
    m_seconds->setObjectName(QStringLiteral("the_time_per_slide"));
    m_seconds->setRange(SlideshowSettings::kFewestSeconds, SlideshowSettings::kMostSeconds);
    m_seconds->setSuffix(QStringLiteral(" s"));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Time per slide")), onItsOwn(m_seconds));

    m_transition = new QComboBox(this);
    m_transition->setObjectName(QStringLiteral("the_transition"));
    static const char *const names[] = {QT_TR_NOOP("None"),     QT_TR_NOOP("Random"),
                                        QT_TR_NOOP("Fade"),     QT_TR_NOOP("Fade through black"),
                                        QT_TR_NOOP("Push"),     QT_TR_NOOP("Slide over"),
                                        QT_TR_NOOP("Wipe"),     QT_TR_NOOP("Zoom in"),
                                        QT_TR_NOOP("Zoom out"), QT_TR_NOOP("Dissolve"),
                                        QT_TR_NOOP("Circle"),   QT_TR_NOOP("Blinds")};
    for (int at = 0; at < everyTransition().size(); ++at)
        anItem(m_transition, names[at], int(everyTransition().at(at)));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Transition")), onItsOwn(m_transition));

    m_transitionTime = new QDoubleSpinBox(this);
    m_transitionTime->setObjectName(QStringLiteral("the_transition_time"));
    m_transitionTime->setDecimals(1);
    m_transitionTime->setSingleStep(0.1);
    m_transitionTime->setRange(SlideshowSettings::kShortestTransition / 1000.0,
                               SlideshowSettings::kLongestTransition / 1000.0);
    m_transitionTime->setSuffix(QStringLiteral(" s"));
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Transition time")), onItsOwn(m_transitionTime));

    // **The color around the picture, and how the picture fills the screen**
    // (10.7.9): the four modes of the owner's slideshow card, and the four
    // numbers of Intelligent, live only while Intelligent is chosen.
    m_background = new QPushButton(this);
    m_background->setObjectName(QStringLiteral("the_background"));
    connect(m_background, &QPushButton::clicked, this, &SlideshowPage::pickTheBackground);
    rows->addRow(aRowCalled(this, QT_TR_NOOP("Background color")), onItsOwn(m_background));

    m_fitMode = new QComboBox(this);
    m_fitMode->setObjectName(QStringLiteral("the_fit_mode"));
    anItem(m_fitMode, QT_TR_NOOP("Cover"), int(FitMode::Cover));
    anItem(m_fitMode, QT_TR_NOOP("Contain"), int(FitMode::Contain));
    anItem(m_fitMode, QT_TR_NOOP("Fill"), int(FitMode::Fill));
    anItem(m_fitMode, QT_TR_NOOP("Intelligent"), int(FitMode::Intelligent));
    connect(m_fitMode, &QComboBox::currentIndexChanged, this, &SlideshowPage::greyWhatIntelligentAloneUses);

    // **The fit mode and its four numbers stand together in one group.**
    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Fit"));
    auto *fitBox = new QWidget(this);
    fitBox->setObjectName(QStringLiteral("the_fit_box"));
    auto *fitRows = new QFormLayout(fitBox);
    fitRows->setContentsMargins(0, 0, 0, 0);
    fitRows->addRow(aRowCalled(fitBox, QT_TR_NOOP("Fit mode")), onItsOwn(m_fitMode));

    const auto aPercentage = [this](const char *name, int most) {
        auto *field = new QSpinBox(this);
        field->setObjectName(QLatin1String(name));
        field->setRange(0, most);
        field->setSuffix(QStringLiteral(" %"));
        return field;
    };
    m_maxZoom = aPercentage("the_largest_zoom", SlideFit::kMostZoom);
    m_maxStretch = aPercentage("the_largest_stretch", SlideFit::kMostStretch);
    m_maxGap = aPercentage("the_largest_gap", SlideFit::kMostGap);
    m_anchor = aPercentage("the_crop_anchor", 100);
    fitRows->addRow(aRowCalled(fitBox, QT_TR_NOOP("Largest zoom")), onItsOwn(m_maxZoom));
    fitRows->addRow(aRowCalled(fitBox, QT_TR_NOOP("Largest stretch")), onItsOwn(m_maxStretch));
    fitRows->addRow(aRowCalled(fitBox, QT_TR_NOOP("Largest gap left")), onItsOwn(m_maxGap));
    fitRows->addRow(aRowCalled(fitBox, QT_TR_NOOP("Crop anchor from the top")), onItsOwn(m_anchor));
    this->rows()->addWidget(fitBox);
    showTheBackground();

    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Playing"));

    m_loop = new QCheckBox(this);
    m_loop->setObjectName(QStringLiteral("loop_the_slideshow"));
    said(m_loop, QT_TR_NOOP("Loop: after the last picture, go on at the first"));
    m_fullScreen = new QCheckBox(this);
    m_fullScreen->setObjectName(QStringLiteral("start_in_full_screen"));
    said(m_fullScreen, QT_TR_NOOP("Start in full screen"));
    m_keepAwake = new QCheckBox(this);
    m_keepAwake->setObjectName(QStringLiteral("keep_the_screen_awake"));
    said(m_keepAwake, QT_TR_NOOP("Keep the screen awake"));
    for (QCheckBox *one : {m_loop, m_fullScreen, m_keepAwake})
        this->rows()->addWidget(one);

    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Countdown"));
    m_countdown = new TextLookBox(QT_TR_NOOP("Show the countdown"), QStringLiteral("the_countdown"), this);
    this->rows()->addWidget(m_countdown);
    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "File name"));
    m_fileName = new TextLookBox(QT_TR_NOOP("Show the file name"), QStringLiteral("the_file_name"), this);
    this->rows()->addWidget(m_fileName);
    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Picture details"));
    m_details = new TextLookBox(QT_TR_NOOP("Show the picture details"), QStringLiteral("the_picture_details"), this);
    this->rows()->addWidget(m_details);
    for (TextLookBox *box : {m_countdown, m_fileName, m_details})
        connect(box, &TextLookBox::colourChosen, this, &SlideshowPage::changed);

    // **The pause mark's opacity** (10.7.2).
    addHeading(QT_TRANSLATE_NOOP("SettingsWindow", "Pause mark"));
    auto *pauseBox = new QWidget(this);
    pauseBox->setObjectName(QStringLiteral("the_pause_mark_box"));
    auto *pauseRows = new QFormLayout(pauseBox);
    pauseRows->setContentsMargins(0, 0, 0, 0);
    m_pauseMarkOpacity = aPercentage("the_pause_mark_opacity", 100);
    pauseRows->addRow(aRowCalled(pauseBox, QT_TR_NOOP("Pause mark opacity")), onItsOwn(m_pauseMarkOpacity));
    this->rows()->addWidget(pauseBox);
}

void SlideshowPage::showTheSettings(const SlideshowSettings &settings)
{
    m_seconds->setValue(settings.seconds);
    m_loop->setChecked(settings.loop);
    choose(m_transition, int(settings.transition));
    m_transitionTime->setValue(settings.transitionMilliseconds / 1000.0);
    m_fullScreen->setChecked(settings.startInFullScreen);
    m_keepAwake->setChecked(settings.keepTheScreenAwake);
    setTheBackground(settings.fit.background);
    choose(m_fitMode, int(settings.fit.mode));
    m_maxZoom->setValue(settings.fit.maxZoom);
    m_maxStretch->setValue(settings.fit.maxStretch);
    m_maxGap->setValue(settings.fit.maxGap);
    m_anchor->setValue(settings.fit.anchor);
    m_pauseMarkOpacity->setValue(settings.pauseMarkOpacity);
    greyWhatIntelligentAloneUses();
    m_countdown->showTheLook(settings.countdown);
    m_fileName->showTheLook(settings.fileName);
    m_details->showTheLook(settings.details);
}

SlideshowSettings SlideshowPage::theSettingsNow() const
{
    SlideshowSettings now;
    now.seconds = m_seconds->value();
    now.loop = m_loop->isChecked();
    now.transition = Transition(m_transition->currentData().toInt());
    now.transitionMilliseconds = qRound(m_transitionTime->value() * 1000.0);
    now.startInFullScreen = m_fullScreen->isChecked();
    now.keepTheScreenAwake = m_keepAwake->isChecked();
    now.fit.background = m_backgroundChosen;
    now.fit.mode = FitMode(m_fitMode->currentData().toInt());
    now.fit.maxZoom = m_maxZoom->value();
    now.fit.maxStretch = m_maxStretch->value();
    now.fit.maxGap = m_maxGap->value();
    now.fit.anchor = m_anchor->value();
    now.pauseMarkOpacity = m_pauseMarkOpacity->value();
    now.countdown = m_countdown->theLookNow();
    now.fileName = m_fileName->theLookNow();
    now.details = m_details->theLookNow();
    return now;
}

void SlideshowPage::putEverythingBack()
{
    showTheSettings(SlideshowSettings());
}

void SlideshowPage::setTheBackground(const QColor &colour)
{
    if (!colour.isValid())
        return;
    m_backgroundChosen = colour;
    showTheBackground();
    emit changed();
}

void SlideshowPage::pickTheBackground()
{
    setTheBackground(QColorDialog::getColor(m_backgroundChosen, this, QString(), QColorDialog::DontUseNativeDialog));
}

void SlideshowPage::showTheBackground()
{
    const int high = fontMetrics().height();
    QPixmap swatch(high * 3, high);
    swatch.fill(m_backgroundChosen);
    m_background->setIconSize(swatch.size());
    m_background->setIcon(QIcon(swatch));
}

void SlideshowPage::greyWhatIntelligentAloneUses()
{
    // **Live only while Intelligent is chosen**, by the owner's word.
    const bool intelligent = FitMode(m_fitMode->currentData().toInt()) == FitMode::Intelligent;
    for (QSpinBox *field : {m_maxZoom, m_maxStretch, m_maxGap, m_anchor})
        field->setEnabled(intelligent);
}
