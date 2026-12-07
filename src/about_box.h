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
// about_box.h 1.2.69

// --- Version history ----------------------------------------------------
// v1.2.69: The icon with its lines measured by what shows; the licence field holds only the licence file
// v1.2.68: Initial release: the About box of the owner's Chrono Vault, with the update of Chrono IP Scanner

class AboutBoxTop;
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

    // The whole window at 100%, title bar and frame included: its first size
    // and its least size (16.5).
    static QSize firstSizeAtAHundred();

    // The licence as the field shows it: the whole of `LICENSE` and nothing
    // else, each paragraph flowing.
    QString licenceText() const;

    QLabel *iconLine() const { return m_icon; }
    QLabel *nameLine() const { return m_name; }
    QLabel *copyrightLine() const { return m_copyright; }
    QLabel *linkLine() const { return m_link; }
    QTextEdit *licenceField() const { return m_licence; }
    QPushButton *checkButton() const { return m_check; }
    QPushButton *closeButton() const { return m_close; }

    // The update check's answer: checking, up to date, GitHub not reached,
    // not installed with an installer (16.8.9).
    QLabel *answerLabel() const { return m_answer; }

protected:
    void done(int result) override;
    void showEvent(QShowEvent *event) override;
    void changeEvent(QEvent *event) override;

private:
    void showAnswer();
    void measureAgain();
    void scaleWithTheProgram();
    QSize theLeastSize() const;

    Settings &m_settings;
    Updater &m_updater;
    QVBoxLayout *m_upper;
    AboutBoxTop *m_top = nullptr;
    QLabel *m_icon;
    QLabel *m_name;
    QLabel *m_copyright;
    QLabel *m_link;
    QTextEdit *m_licence;
    QPushButton *m_check;
    QLabel *m_answer;
    QPushButton *m_close;
    int m_scaleDrawnAt = 100;
};
