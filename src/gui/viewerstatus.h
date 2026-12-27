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
#ifndef VIEWERSTATUS_H
#define VIEWERSTATUS_H

#include <QObject>

#include "xbinary.h"

class QLabel;
class QStatusBar;

class ViewerStatus : public QObject {
public:
    explicit ViewerStatus(QStatusBar *pBar);

    void clear();
    void showFile(const QString &sNativePath, qint64 nSize, XBinary::FT fileType);
    void showSelection(const XBinary::XFHEADER &xfHeader);
    void showFileType(XBinary::FT fileType);

protected:
    bool eventFilter(QObject *pObject, QEvent *pEvent) override;

private:
    void updateFileLabel();

    QLabel *m_pFile;
    QLabel *m_pSelection;
    QLabel *m_pSize;
    QLabel *m_pType;
    QString m_sFileText;
};

#endif  // VIEWERSTATUS_H
