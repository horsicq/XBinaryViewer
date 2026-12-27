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
#include "guimainwindow.h"

#include <QAction>
#include <QApplication>
#include <QClipboard>
#include <QCloseEvent>
#include <QDir>
#include <QDragEnterEvent>
#include <QFileDialog>
#include <QFileInfo>
#include <QMenu>
#include <QMessageBox>
#include <QMimeData>
#include <QPixmap>
#include <QToolBar>
#include <QUrl>

#include "../global.h"
#include "dialogabout.h"
#include "dialogdemangle.h"
#include "dialogoptions.h"
#include "dialogshortcuts.h"
#include "ui_guimainwindow.h"
#include "viewersettings.h"
#include "viewerstatus.h"

namespace {
class WaitCursor {
    Q_DISABLE_COPY(WaitCursor)
public:
    WaitCursor() { QApplication::setOverrideCursor(Qt::WaitCursor); }
    ~WaitCursor() { QApplication::restoreOverrideCursor(); }
};

QString firstLocalFile(const QMimeData *pData)
{
    const QList<QUrl> urls = pData->urls();
    if (urls.isEmpty() || !urls.first().isLocalFile()) {
        return QString();
    }

    return urls.first().toLocalFile();
}
}  // namespace

GuiMainWindow::GuiMainWindow(QWidget *pParent) : QMainWindow(pParent), ui(new Ui::GuiMainWindow)
{
    ui->setupUi(this);
    setupWelcomePage();
    setAcceptDrops(true);

    ViewerSettings::load(g_xOptions, g_xShortcuts);
    ui->widgetViewer->setGlobal(&g_xShortcuts, &g_xOptions);
    createMenus();
    updateShortcuts();
    g_pStatus = new ViewerStatus(ui->statusbar);
    setCurrentFile(QString());

    connect(&g_xOptions, &XOptions::openFile, this, &GuiMainWindow::processFile);
    connect(&g_xOptions, &XOptions::errorMessage, this, &GuiMainWindow::errorMessageSlot);
    connect(ui->widgetViewer, &XFWidgetAdvanced::headerSelected, g_pStatus, &ViewerStatus::showSelection);
    connect(ui->widgetViewer, &XFWidgetAdvanced::fileTypeChanged, g_pStatus, &ViewerStatus::showFileType);

    adjustView();
    const QByteArray baGeometry = g_xOptions.getSizeRecord("MainWindow");
    if (!baGeometry.isEmpty()) {
        restoreGeometry(baGeometry);
    }
    queueStartupFile();
}

GuiMainWindow::~GuiMainWindow()
{
    closeCurrentFile();
    g_xOptions.save();
    g_xShortcuts.save();
}

void GuiMainWindow::setupWelcomePage()
{
    QPixmap logoPixmap(QStringLiteral(":/images/about.png"));
    ui->labelLogo->setPixmap(logoPixmap.scaled(QSize(190, 207), Qt::KeepAspectRatio, Qt::SmoothTransformation));
    ui->labelLogo->setAccessibleName(tr("XBinaryViewer logo"));
    ui->welcomeCard->setAccessibleName(tr("Open a binary file"));
    ui->pushButtonOpen->setIcon(QIcon(XOptions::getIconPath(XOptions::ICONTYPE_OPEN)));
    ui->pushButtonOpen->setAccessibleDescription(tr("Choose a local file to inspect"));
    ui->pushButtonOpen->setToolTip(tr("Choose a local file to inspect"));
    connect(ui->pushButtonOpen, &QPushButton::clicked, this, &GuiMainWindow::actionOpenSlot);
}

void GuiMainWindow::queueStartupFile()
{
    // Let the window appear before loading the first non-option argument.
    const QStringList arguments = QCoreApplication::arguments();
    for (int i = 1; i < arguments.size(); ++i) {
        if (!arguments.at(i).startsWith('-')) {
            QMetaObject::invokeMethod(this, "processFile", Qt::QueuedConnection, Q_ARG(QString, arguments.at(i)));
            break;
        }
    }
}

void GuiMainWindow::createMenus()
{
    QMenu *pMenuFile = ui->menubar->addMenu(tr("&File"));
    QMenu *pMenuTools = ui->menubar->addMenu(tr("&Tools"));
    QMenu *pMenuHelp = ui->menubar->addMenu(tr("&Help"));

    const auto action = [this](XOptions::ICONTYPE icon, const QString &sText, const QString &sTip, void (GuiMainWindow::*slot)()) {
        QAction *pAction = new QAction(QIcon(XOptions::getIconPath(icon)), sText, this);
        pAction->setStatusTip(sTip);
        connect(pAction, &QAction::triggered, this, slot);
        return pAction;
    };

    g_pActionOpen = action(XOptions::ICONTYPE_OPEN, tr("&Open File..."), tr("Open a local file for binary analysis"), &GuiMainWindow::actionOpenSlot);
    g_pActionClose = action(XOptions::ICONTYPE_REMOVE, tr("&Close File"), tr("Close the current file"), &GuiMainWindow::closeCurrentFile);
    g_pActionClose->setObjectName(QStringLiteral("actionClose"));
    g_pActionCopyPath = action(XOptions::ICONTYPE_COPY, tr("Copy File &Path"), tr("Copy the full path of the current file"), &GuiMainWindow::actionCopyPathSlot);
    g_pActionCopyPath->setObjectName(QStringLiteral("actionCopyPath"));
    g_pActionExit = new QAction(QIcon(XOptions::getIconPath(XOptions::ICONTYPE_EXIT)), tr("E&xit"), this);
    g_pActionExit->setStatusTip(tr("Exit XBinaryViewer"));
    g_pActionExit->setMenuRole(QAction::QuitRole);
    connect(g_pActionExit, &QAction::triggered, this, &QWidget::close);

    QAction *pActionOptions = action(XOptions::ICONTYPE_OPTION, tr("&Options..."), tr("Configure appearance, analysis, and file handling"),
                                     &GuiMainWindow::actionOptionsSlot);
    QAction *pActionAbout = action(XOptions::ICONTYPE_INFO, tr("&About XBinaryViewer"), tr("Show version, project, and contributor information"),
                                   &GuiMainWindow::actionAboutSlot);
    QAction *pActionShortcuts = action(XOptions::ICONTYPE_SHORTCUT, tr("&Keyboard Shortcuts..."), tr("Review and customize keyboard shortcuts"),
                                       &GuiMainWindow::actionShortcutsSlot);
    QAction *pActionDemangle = action(XOptions::ICONTYPE_DEMANGLE, tr("&Demangle Symbol..."), tr("Convert a mangled symbol to a readable name"),
                                      &GuiMainWindow::actionDemangleSlot);
    pActionOptions->setMenuRole(QAction::PreferencesRole);
    pActionAbout->setMenuRole(QAction::AboutRole);

    pMenuFile->addAction(g_pActionOpen);
    QMenu *pRecentFilesMenu = g_xOptions.createRecentFilesMenu(this);
    pRecentFilesMenu->setTitle(tr("Open &Recent"));
    pRecentFilesMenu->setIcon(QIcon(XOptions::getIconPath(XOptions::ICONTYPE_FILE)));
    pMenuFile->addMenu(pRecentFilesMenu);
    pMenuFile->addSeparator();
    pMenuFile->addAction(g_pActionCopyPath);
    pMenuFile->addAction(g_pActionClose);
    pMenuFile->addSeparator();
    pMenuFile->addAction(g_pActionExit);
    pMenuTools->addAction(pActionDemangle);
    pMenuTools->addAction(pActionShortcuts);
    pMenuTools->addSeparator();
    pMenuTools->addAction(pActionOptions);
    pMenuHelp->addAction(pActionAbout);

    QToolBar *pToolBar = addToolBar(tr("Main toolbar"));
    pToolBar->setObjectName(QStringLiteral("mainToolBar"));
    pToolBar->setMovable(false);
    pToolBar->setFloatable(false);
    pToolBar->setIconSize(QSize(16, 16));
    pToolBar->setToolButtonStyle(Qt::ToolButtonTextBesideIcon);
    pToolBar->addAction(g_pActionOpen);
    pToolBar->addAction(g_pActionClose);
    pToolBar->addAction(g_pActionCopyPath);
    pToolBar->addSeparator();
    pToolBar->addAction(pActionOptions);
}

void GuiMainWindow::updateShortcuts()
{
    g_pActionOpen->setShortcut(g_xShortcuts.getShortcut(X_ID_FILE_OPEN));
    g_pActionClose->setShortcut(g_xShortcuts.getShortcut(X_ID_FILE_CLOSE));
    g_pActionExit->setShortcut(g_xShortcuts.getShortcut(X_ID_FILE_EXIT));
}

void GuiMainWindow::actionCopyPathSlot()
{
    if (!windowFilePath().isEmpty()) {
        QApplication::clipboard()->setText(QDir::toNativeSeparators(windowFilePath()));
    }
}

void GuiMainWindow::errorMessageSlot(const QString &sText)
{
    QMessageBox::critical(this, tr("Error"), sText);
}

void GuiMainWindow::actionOpenSlot()
{
    QString sDirectory = g_xOptions.getLastDirectory();

    QString sFileName = QFileDialog::getOpenFileName(this, tr("Open file") + QString("..."), sDirectory, tr("All files") + QString(" (*)"));

    if (!sFileName.isEmpty()) {
        processFile(sFileName);
    }
}

void GuiMainWindow::actionOptionsSlot()
{
    DialogOptions dialogOptions(this, &g_xOptions, XOptions::GROUPID_FILE);
    dialogOptions.setGlobal(&g_xShortcuts, &g_xOptions);
    dialogOptions.exec();

    adjustView();
}

void GuiMainWindow::actionAboutSlot()
{
    DialogAbout dialogAbout(this);
    dialogAbout.setGlobal(&g_xShortcuts, &g_xOptions);
    dialogAbout.exec();
}

void GuiMainWindow::adjustView()
{
    ui->widgetViewer->adjustView();

    g_xOptions.adjustStayOnTop(this);
    g_xOptions.adjustWidget(this, XOptions::ID_VIEW_FONT_CONTROLS);

    ui->labelLogo->setVisible(g_xOptions.isShowLogo());
}

void GuiMainWindow::processFile(const QString &sFileName)
{
    if (sFileName.isEmpty() || !QFileInfo(sFileName).isFile()) {
        errorMessageSlot(tr("Cannot open file") + QString(": %1").arg(QDir::toNativeSeparators(sFileName)));
        return;
    }

    g_xOptions.setLastFileName(sFileName);
    closeCurrentFile();

    XBinary::FT fileType;
    {
        WaitCursor busy;
        fileType = XFormats::getPrefFileType(sFileName, XBinary::FT_FLAG_FORMATS);
        ui->widgetViewer->setData(XFormats::createINDATA(fileType, sFileName), XFWidgetAdvanced::OPTIONS{});
    }

    adjustView();
    setCurrentFile(sFileName, fileType);
    if (!g_bSplitterRestored) {
        ui->widgetViewer->restoreSplitterState(g_xOptions.getSizeRecord("Splitter"));
        g_bSplitterRestored = true;
    }
}

void GuiMainWindow::closeCurrentFile()
{
    ui->stackedWidget->setCurrentWidget(ui->pageClose);
    ui->widgetViewer->clear();
    setCurrentFile(QString());
}

void GuiMainWindow::setCurrentFile(const QString &sFileName, XBinary::FT fileType)
{
    const bool bOpen = !sFileName.isEmpty();
    g_pActionClose->setEnabled(bOpen);
    g_pActionCopyPath->setEnabled(bOpen);
    setWindowFilePath(sFileName);

    QString sTitle = XOptions::getTitle(X_APPLICATIONDISPLAYNAME, X_APPLICATIONVERSION);
    if (bOpen) {
        const QString sNativePath = QDir::toNativeSeparators(sFileName);
        sTitle += " - " + sNativePath;
        g_pStatus->showFile(sNativePath, QFileInfo(sFileName).size(), fileType);
    } else {
        g_pStatus->clear();
    }

    setWindowTitle(sTitle);
    ui->stackedWidget->setCurrentWidget(bOpen ? ui->pageViewer : ui->pageClose);
}

void GuiMainWindow::closeEvent(QCloseEvent *pEvent)
{
    // All window/widget sizes go through XOptions (serialized into ID_VIEW_SIZES),
    // so they honor the same native-vs-portable storage as every other option.
    g_xOptions.setSizeRecord("MainWindow", saveGeometry());

    // Only persist the splitter if a file was actually shown this session;
    // otherwise the never-laid-out default sizes would clobber the saved state.
    if (g_bSplitterRestored) {
        g_xOptions.setSizeRecord("Splitter", ui->widgetViewer->saveSplitterState());
    }

    QMainWindow::closeEvent(pEvent);
}

void GuiMainWindow::dragEnterEvent(QDragEnterEvent *pEvent)
{
    dragMoveEvent(pEvent);
}

void GuiMainWindow::dragMoveEvent(QDragMoveEvent *pEvent)
{
    if (QFileInfo(firstLocalFile(pEvent->mimeData())).isFile()) {
        pEvent->acceptProposedAction();
    }
}

void GuiMainWindow::dropEvent(QDropEvent *pEvent)
{
    const QString sFileName = firstLocalFile(pEvent->mimeData());
    if (!sFileName.isEmpty()) {
        pEvent->acceptProposedAction();
        processFile(XBinary::convertFileName(sFileName));
    }
}

void GuiMainWindow::actionShortcutsSlot()
{
    DialogShortcuts dialogShortcuts(this);
    dialogShortcuts.setGlobal(&g_xShortcuts, &g_xOptions);
    dialogShortcuts.setData(&g_xShortcuts);

    dialogShortcuts.exec();

    adjustView();
    updateShortcuts();
}

void GuiMainWindow::actionDemangleSlot()
{
    DialogDemangle dialogDemangle(this);
    dialogDemangle.setGlobal(&g_xShortcuts, &g_xOptions);

    dialogDemangle.exec();
}
