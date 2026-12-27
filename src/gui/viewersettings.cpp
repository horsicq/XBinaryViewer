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
#include "viewersettings.h"

#include <QApplication>
#include <QFile>
#include <QPalette>

#include "../global.h"
#include "dialogoptions.h"
#include "xoptions.h"
#include "xshortcuts.h"

namespace {
void registerAppearance(XOptions &options)
{
    options.setName(X_OPTIONSFILE);
    options.addID(XOptions::ID_VIEW_STYLE, "Fusion");
    options.addID(XOptions::ID_VIEW_QSS, "");
    options.addID(XOptions::ID_VIEW_LANG, "System");
}

void applyDefaultTheme()
{
    QPalette palette;

    palette.setColor(QPalette::Window, QColor("#f4f7fb"));
    palette.setColor(QPalette::WindowText, QColor("#1f2937"));
    palette.setColor(QPalette::Base, QColor("#ffffff"));
    palette.setColor(QPalette::AlternateBase, QColor("#f8fafc"));
    palette.setColor(QPalette::ToolTipBase, QColor("#172033"));
    palette.setColor(QPalette::ToolTipText, QColor("#ffffff"));
    palette.setColor(QPalette::Text, QColor("#1f2937"));
    palette.setColor(QPalette::Button, QColor("#ffffff"));
    palette.setColor(QPalette::ButtonText, QColor("#1f2937"));
    palette.setColor(QPalette::BrightText, QColor("#b42318"));
    palette.setColor(QPalette::Link, QColor("#245fca"));
    palette.setColor(QPalette::LinkVisited, QColor("#6941c6"));
    palette.setColor(QPalette::Highlight, QColor("#2f6feb"));
    palette.setColor(QPalette::HighlightedText, QColor("#ffffff"));
    palette.setColor(QPalette::Light, QColor("#ffffff"));
    palette.setColor(QPalette::Midlight, QColor("#edf1f7"));
    palette.setColor(QPalette::Mid, QColor("#cbd5e1"));
    palette.setColor(QPalette::Dark, QColor("#64748b"));
    palette.setColor(QPalette::Shadow, QColor("#0f172a"));
#if QT_VERSION >= QT_VERSION_CHECK(5, 12, 0)
    palette.setColor(QPalette::PlaceholderText, QColor("#718096"));
#endif

    qApp->setPalette(palette);

    QFile styleSheetFile(QStringLiteral(":/styles/modern.qss"));

    if (styleSheetFile.open(QIODevice::ReadOnly | QIODevice::Text)) {
        qApp->setStyleSheet(QString::fromUtf8(styleSheetFile.readAll()));
    }
}

}  // namespace

void ViewerSettings::applyAppearance()
{
    // Install translations and the style before constructing the first widget.
    XOptions options;
    registerAppearance(options);
    options.load();
    XOptions::adjustApplicationView(X_APPLICATIONNAME, &options);

    // Keep an explicit theme, falling back to the bundled theme if it failed to load.
    if (qApp->styleSheet().isEmpty()) {
        applyDefaultTheme();
    }
}

void ViewerSettings::load(XOptions &options, XShortcuts &shortcuts)
{
    // Font defaults depend on the applied style. Load the complete set here.
    registerAppearance(options);
    options.addID(XOptions::ID_VIEW_FONT_CONTROLS, XOptions::getDefaultFont().toString());
    options.addID(XOptions::ID_VIEW_FONT_TABLEVIEWS, XOptions::getMonoFont().toString());
    options.addID(XOptions::ID_VIEW_FONT_TREEVIEWS, XOptions::getDefaultFont().toString());
    options.addID(XOptions::ID_VIEW_FONT_TEXTEDITS, XOptions::getMonoFont().toString());
    options.addID(XOptions::ID_VIEW_STAYONTOP, false);
    options.addID(XOptions::ID_VIEW_SHOWLOGO, true);
    options.addID(XOptions::ID_FILE_SAVELASTDIRECTORY, true);
    options.addID(XOptions::ID_FILE_SAVEBACKUP, true);
    options.addID(XOptions::ID_FILE_SAVERECENTFILES, true);
    options.addID(XOptions::ID_VIEW_SIZES, "");

    options.addID(XOptions::ID_FEATURE_READBUFFERSIZE, 8 * 1024);
    options.addID(XOptions::ID_FEATURE_FILEBUFFERSIZE, 2 * 1024 * 1024);

#ifdef USE_XSIMD
#ifdef Q_PROCESSOR_X86
    options.addID(XOptions::ID_FEATURE_SSE2, true);
    options.addID(XOptions::ID_FEATURE_AVX2, true);
#endif
#endif

#ifdef Q_OS_WIN
    options.addID(XOptions::ID_FILE_CONTEXT, "*");
#endif

    options.addID(XOptions::ID_SCAN_ENGINE_DIE_ENABLED, true);
    options.addID(XOptions::ID_SCAN_ENGINE_YARA_ENABLED, true);

    DialogOptions::setDefaultValues(&options);
    options.load();

    shortcuts.setName(X_SHORTCUTSFILE);
    shortcuts.setNative(options.isNative());

    shortcuts.addGroup(XShortcuts::GROUPID_HEX);
    shortcuts.addGroup(XShortcuts::GROUPID_DISASM);
    shortcuts.addGroup(XShortcuts::GROUPID_TABLE);

    shortcuts.addId(X_ID_FILE_OPEN);
    shortcuts.addId(X_ID_FILE_CLOSE);
    shortcuts.addId(X_ID_FILE_EXIT);

    shortcuts.load();
}
