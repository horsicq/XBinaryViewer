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
#include <QApplication>
#include <QIcon>
#include <cstdio>

#include "../global.h"
#include "guimainwindow.h"
#include "viewersettings.h"

#ifdef USE_YARA
#include "xyara.h"
#endif
#ifdef USE_XSIMD
#include "xsimd.h"
#endif
#ifdef XBV_SMOKE_TEST
#include "smoke/xbvsmoke.h"
#endif

namespace {
// These libraries have process-wide state. They must outlive the window and
// all its child widgets, including when the smoke driver returns early.
class ViewerRuntime {
    Q_DISABLE_COPY(ViewerRuntime)
public:
    ViewerRuntime()
    {
#ifdef USE_XSIMD
        xsimd_init();
#endif
#ifdef USE_YARA
        XYara::initialize();
#endif
    }

    ~ViewerRuntime()
    {
#ifdef USE_YARA
        XYara::finalize();
#endif
#ifdef USE_XSIMD
        xsimd_cleanup();
#endif
    }
};

bool printCommandLineInfo(int argc, char *argv[])
{
    for (int i = 1; i < argc; i++) {
        const QLatin1String sArgument(argv[i]);

        if ((sArgument == "--version") || (sArgument == "-v")) {
            QString sInfo = QString("%1 v%2").arg(X_APPLICATIONDISPLAYNAME, X_APPLICATIONVERSION);
            printf("%s\n", sInfo.toUtf8().data());

            return true;
        }

        if ((sArgument == "--help") || (sArgument == "-h")) {
            printf("Usage: %s [options] [file]\n", X_APPLICATIONDISPLAYNAME);
            printf("Options:\n");
            printf("  -h, --help     Show this help and exit\n");
            printf("  -v, --version  Show version information and exit\n");

            return true;
        }
    }

    return false;
}
}  // namespace

int main(int argc, char *argv[])
{
#if QT_VERSION >= QT_VERSION_CHECK(5, 6, 0)
#if QT_VERSION < QT_VERSION_CHECK(6, 0, 0)
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    QCoreApplication::setAttribute(Qt::AA_UseHighDpiPixmaps);
#endif
#endif
#ifdef Q_OS_MAC
#ifndef QT_DEBUG
    QCoreApplication::setLibraryPaths(QStringList(QString(argv[0]).remove("MacOS/XBinaryViewer") + "PlugIns"));
#endif
#endif
    configureApplicationIdentity();
    if (printCommandLineInfo(argc, argv)) {
        return 0;
    }

#ifndef QT_DEBUG
    qputenv("QT_LOGGING_RULES", "qt.*=false");
#endif

#if QT_VERSION >= QT_VERSION_CHECK(5, 7, 0)
    // Once an application style sheet is installed, Qt stops propagating fonts and
    // palettes from parent widgets to children (QWidget::setFont on the main
    // window never reaches the controls), which silently disables Options ->
    // Fonts under the bundled theme. This attribute restores the propagation and
    // must be set before the QApplication is constructed.
    QCoreApplication::setAttribute(Qt::AA_UseStyleSheetPropagationInWidgetStyles, true);
#endif

    QApplication a(argc, argv);
    a.setWindowIcon(QIcon(QStringLiteral(":/images/app-icon.png")));

    ViewerSettings::applyAppearance();
    ViewerRuntime runtime;
    GuiMainWindow w;
    w.show();

#ifdef XBV_SMOKE_TEST
    {
        // Environment-activated GUI smoke test (see smoke/xbvsmoke.h). Runs the
        // whole sweep inside this process and exits with the failure count.
        XBVSmoke::OPTIONS smokeOptions;

        if (XBVSmoke::optionsFromEnvironment(&smokeOptions)) {
            QApplication::setAttribute(Qt::AA_DontUseNativeDialogs);
            XBVSmoke smoke(&w, smokeOptions);

            return smoke.run();
        }
    }
#endif

    return a.exec();
}
