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
#include "viewerstatus.h"

#include <QEvent>
#include <QLabel>
#include <QStatusBar>
#include <limits>

#include "guimainwindow.h"

namespace {
QLabel *addSegment(QStatusBar *pBar, const QString &sName, const QString &sAccessibleName)
{
    QLabel *pLabel = new QLabel(pBar);
    pLabel->setObjectName(sName);
    pLabel->setProperty("statusSegment", true);
    pLabel->setAccessibleName(sAccessibleName);
    pBar->addPermanentWidget(pLabel);
    return pLabel;
}
}  // namespace

ViewerStatus::ViewerStatus(QStatusBar *pBar) : QObject(pBar), m_pFile(new QLabel(pBar))
{
    // Keep the existing translation context and object names used by QSS.
    m_pFile->setObjectName(QStringLiteral("statusFile"));
    m_pFile->setAccessibleName(GuiMainWindow::tr("Current file"));
    m_pFile->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_pFile->setSizePolicy(QSizePolicy::Ignored, QSizePolicy::Preferred);
    m_pFile->installEventFilter(this);
    pBar->addWidget(m_pFile, 1);

    m_pSelection = addSegment(pBar, QStringLiteral("statusSelection"), GuiMainWindow::tr("Current selection"));
    m_pSelection->setTextInteractionFlags(Qt::TextSelectableByMouse);
    m_pSize = addSegment(pBar, QStringLiteral("statusSize"), GuiMainWindow::tr("File size"));
    m_pType = addSegment(pBar, QStringLiteral("statusType"), GuiMainWindow::tr("Detected file type"));
}

void ViewerStatus::clear()
{
    m_sFileText = GuiMainWindow::tr("Ready — open or drop a file");
    updateFileLabel();
    m_pFile->setToolTip(GuiMainWindow::tr("No file is open"));
    m_pSelection->clear();
    m_pSize->clear();
    m_pType->clear();
}

void ViewerStatus::showFile(const QString &sNativePath, qint64 nSize, XBinary::FT fileType)
{
    // setData() may have already emitted the initial selection. Keep it.
    m_sFileText = GuiMainWindow::tr("File") + ": " + sNativePath;
    updateFileLabel();
    m_pFile->setToolTip(sNativePath);
    m_pSize->setText(GuiMainWindow::tr("Size") + ": " + XBinary::bytesCountToString(nSize));
    showFileType(fileType);
}

void ViewerStatus::showFileType(XBinary::FT fileType)
{
    m_pType->setText(GuiMainWindow::tr("Type") + ": " + XBinary::fileTypeIdToString(fileType));
}

void ViewerStatus::showSelection(const XBinary::XFHEADER &xfHeader)
{
    // Command nodes (Hex, Strings, Entropy...) are tools, not file structures - no offset to show
    if (xfHeader.xfType == XBinary::XFTYPE_COMMAND) {
        m_pSelection->clear();
        return;
    }

    QString sText = GuiMainWindow::tr("Selection") + QString(" — ") + GuiMainWindow::tr("Offset") + QString(": 0x%1").arg(QString::number(xfHeader.xLoc.nLocation, 16));

    qint64 nSize = xfHeader.nSize;

    // A TABLE node's nSize is the size of one row; show the whole table
    // (mirrors XFTreeModel::getItemSize)
    if ((nSize > 0) && (xfHeader.xfType == XBinary::XFTYPE_TABLE) && !xfHeader.listRowLocations.isEmpty()) {
        qint64 nRows = xfHeader.listRowLocations.count();

        if (nSize <= std::numeric_limits<qint64>::max() / nRows) {
            nSize *= nRows;
        }
    }

    if (nSize > 0) {
        sText += QString(" ") + GuiMainWindow::tr("Size") + QString(": 0x%1").arg(QString::number(nSize, 16));
    }

    m_pSelection->setText(sText);
}

void ViewerStatus::updateFileLabel()
{
    // A long path must leave room for the permanent segments.
    const int nWidth = m_pFile->contentsRect().width();
    m_pFile->setText(nWidth > 0 ? m_pFile->fontMetrics().elidedText(m_sFileText, Qt::ElideMiddle, nWidth) : m_sFileText);
}

bool ViewerStatus::eventFilter(QObject *pObject, QEvent *pEvent)
{
    if (pObject == m_pFile && (pEvent->type() == QEvent::Resize || pEvent->type() == QEvent::FontChange)) {
        updateFileLabel();
    }
    return QObject::eventFilter(pObject, pEvent);
}
