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

#pragma once

#include <QDialog>

// --- Version ------------------------------------------------------------
// about_box.h 1.2.71

// --- Version history ----------------------------------------------------
// v1.2.71: The answer placed by the box itself, centred on the row of buttons
// v1.2.70: The parts and sizes of the application requirements 6; the licence field with its own scroll bar
// v1.2.69: The icon with its lines measured by what shows; the licence field holds only the licence file
// v1.2.68: Initial release: the About box of the owner's Chrono Vault, with the update of Chrono IP Scanner

class AboutBoxTop;
class AboutButton;
class LicenceField;
class QScrollBar;
class QVBoxLayout;
class QLabel;
class QPushButton;
class QTextEdit;
class Settings;
class Updater;

// **About Chrono Viewer** (16.5), which F1 opens: the program's icon with
// its name and version, the copyright and the link to GitHub beside it, the
// three lines together exactly as tall as the icon; the licence in a field
// that scrolls; Check for update with its answer at the bottom left and
// Close at the bottom right. A window, not a message box: it can be resized,
// it comes back where it was left, and it shuts nothing else out.
class AboutBox : public QDialog
{
    Q_OBJECT

public:
    AboutBox(Settings &settings, Updater &updater, QWidget *parent = nullptr);

    // The window's content at 100%, without the desktop's title bar and
    // frame: its first size and its least size (16.5).
    static QSize firstSizeAtAHundred();

    // The licence as the field shows it: the whole of `LICENSE` and nothing
    // else, each paragraph flowing.
    QString licenceText() const;

    QLabel *iconLine() const { return m_icon; }
    QLabel *nameLine() const { return m_name; }
    QLabel *copyrightLine() const { return m_copyright; }
    QLabel *linkLine() const { return m_link; }
    QTextEdit *licenceField() const;
    // The text box with its border, and its scroll bar beside it.
    QWidget *licenceBox() const;
    QScrollBar *licenceScrollBar() const;
    QPushButton *checkButton() const;
    QPushButton *closeButton() const;

    // The update check's answer: checking, up to date, GitHub not reached,
    // not installed with an installer (16.8.9).
    QLabel *answerLabel() const { return m_answer; }

protected:
    void done(int result) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;
    bool eventFilter(QObject *watched, QEvent *event) override;

private:
    void showAnswer();
    void measureAgain();
    void placeTheAnswer();
    void takeTheLookOfTheBox();
    void scaleWithTheProgram();
    QSize theLeastSize() const;

    Settings &m_settings;
    Updater &m_updater;
    QVBoxLayout *m_upper;
    QVBoxLayout *m_outer = nullptr;
    AboutBoxTop *m_top = nullptr;
    QLabel *m_icon;
    QLabel *m_name;
    QLabel *m_copyright;
    QLabel *m_link;
    LicenceField *m_field;
    AboutButton *m_check;
    QLabel *m_answer;
    AboutButton *m_close;
    int m_scaleDrawnAt = 100;
};
