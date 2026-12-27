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
#include "dialogoptions.h"

#include "../global.h"
#include "searchsignaturesoptionswidget.h"
#include "xscanengineoptionswidget.h"
#include "xdisasmviewoptionswidget.h"
#include "xhexviewoptionswidget.h"
#include "xinfodboptionswidget.h"
#include "xonlinetoolsoptionswidget.h"
#include "ui_dialogoptions.h"

namespace {
template <typename Page>
void addOptionsPage(XOptionsWidget *pWidget, XOptions *pOptions, const QString &sTitle, XOptions::ICONTYPE icon)
{
    Page *pPage = new Page(pWidget);
    pWidget->addPage(pPage, sTitle, icon);
    pPage->setOptions(pOptions);
}
}  // namespace

void DialogOptions::setDefaultValues(XOptions *pOptions)
{
    XScanEngineOptionsWidget::setDefaultValues(pOptions);
    SearchSignaturesOptionsWidget::setDefaultValues(pOptions);
    XHexViewOptionsWidget::setDefaultValues(pOptions);
    XDisasmViewOptionsWidget::setDefaultValues(pOptions);
    XOnlineToolsOptionsWidget::setDefaultValues(pOptions);
    XInfoDBOptionsWidget::setDefaultValues(pOptions);
}

DialogOptions::DialogOptions(QWidget *pParent, XOptions *pOptions, XOptions::GROUPID groupId) : XShortcutsDialog(pParent), ui(new Ui::DialogOptions)
{
    ui->setupUi(this);

    XOptionsWidget *pWidget = ui->widgetOptions;
    pWidget->setOptions(pOptions, X_APPLICATIONDISPLAYNAME);
    addOptionsPage<XScanEngineOptionsWidget>(pWidget, pOptions, tr("Scan"), XOptions::ICONTYPE_SCAN);
    addOptionsPage<SearchSignaturesOptionsWidget>(pWidget, pOptions, tr("Signatures"), XOptions::ICONTYPE_SIGNATURE);
    addOptionsPage<XHexViewOptionsWidget>(pWidget, pOptions, tr("Hex"), XOptions::ICONTYPE_HEX);
    addOptionsPage<XDisasmViewOptionsWidget>(pWidget, pOptions, tr("Disasm"), XOptions::ICONTYPE_DISASM);
    addOptionsPage<XOnlineToolsOptionsWidget>(pWidget, pOptions, tr("Online tools"), XOptions::ICONTYPE_TOOL);
    addOptionsPage<XInfoDBOptionsWidget>(pWidget, pOptions, tr("Info"), XOptions::ICONTYPE_INFO);
    pWidget->setCurrentPage(groupId);
}

DialogOptions::~DialogOptions()
{
    delete ui;
}

void DialogOptions::adjustView()
{
    ui->widgetOptions->adjustView();
}

void DialogOptions::setGlobal(XShortcuts *pShortcuts, XOptions *pXOptions)
{
    XShortcutsDialog::setGlobal(pShortcuts, pXOptions);
    ui->widgetOptions->setGlobal(pShortcuts, pXOptions);
}
