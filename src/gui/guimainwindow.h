/* Copyright (c) 2019-2026 hors<horsicq@gmail.com>
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in all
 * copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN THE
 * SOFTWARE.
 */
#ifndef GUIMAINWINDOW_H
#define GUIMAINWINDOW_H

#include <QMainWindow>
#include <memory>

#include "xbinary.h"
#include "xoptions.h"
#include "xshortcuts.h"

namespace Ui {
class GuiMainWindow;
}

class ViewerStatus;

class GuiMainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit GuiMainWindow(QWidget *pParent = nullptr);
    ~GuiMainWindow() override;

protected:
    void closeEvent(QCloseEvent *pEvent) override;
    void dragEnterEvent(QDragEnterEvent *pEvent) override;
    void dragMoveEvent(QDragMoveEvent *pEvent) override;
    void dropEvent(QDropEvent *pEvent) override;

private slots:
    // The smoke driver also invokes these two entry points by name.
    void processFile(const QString &sFileName);
    void closeCurrentFile();

private:
    void setupWelcomePage();
    void createMenus();
    void updateShortcuts();
    void queueStartupFile();
    void setCurrentFile(const QString &sFileName, XBinary::FT fileType = XBinary::FT_UNKNOWN);
    void adjustView();
    void actionOpenSlot();
    void actionCopyPathSlot();
    void actionDemangleSlot();
    void actionShortcutsSlot();
    void actionOptionsSlot();
    void actionAboutSlot();
    void errorMessageSlot(const QString &sText);

    std::unique_ptr<Ui::GuiMainWindow> ui;
    XOptions g_xOptions;
    XShortcuts g_xShortcuts;
    QAction *g_pActionOpen;
    QAction *g_pActionClose;
    QAction *g_pActionExit;
    QAction *g_pActionCopyPath;
    ViewerStatus *g_pStatus;
    bool g_bSplitterRestored = false;
};

#endif  // GUIMAINWINDOW_H
