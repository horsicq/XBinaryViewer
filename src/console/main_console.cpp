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

#include <QCommandLineOption>
#include <QCommandLineParser>
#include <QCoreApplication>
#include <QFileInfo>
#include <QTextStream>

#include <memory>

#include "../global.h"
#include "xfmodel_header.h"
#include "xfmodel_table.h"
#include "xformats.h"
#include "xftree_model.h"

namespace {

qint32 printError(const QString &sMessage)
{
    QTextStream(stderr) << sMessage << "\n";
    return 1;
}

// The tree and structure models use different export enums. Only the tree
// distinguishes "formatted" from the default, titled text output.
struct OutputFormat {
    XBinary::FORMATTYPE tree;
    XFModel::EXPORT_FORMAT structure;
};

OutputFormat parseOutputFormat(const QString &sValue)
{
    const QString sFormat = sValue.toLower();

    if (sFormat == "xml") {
        return {XBinary::FORMATTYPE_XML, XFModel::EXPORT_XML};
    }
    if (sFormat == "json") {
        return {XBinary::FORMATTYPE_JSON, XFModel::EXPORT_JSON};
    }
    if (sFormat == "csv") {
        return {XBinary::FORMATTYPE_CSV, XFModel::EXPORT_CSV};
    }
    if (sFormat == "tsv") {
        return {XBinary::FORMATTYPE_TSV, XFModel::EXPORT_TSV};
    }
    if (sFormat == "formatted") {
        return {XBinary::FORMATTYPE_PLAINTEXT, XFModel::EXPORT_PLAINTEXT};
    }

    return {XBinary::FORMATTYPE_TEXT, XFModel::EXPORT_PLAINTEXT};
}

QString renderStructure(XFModel &model, const XBinary::INDATA &inData, const XBinary::XFHEADER &header, XFModel::EXPORT_FORMAT format)
{
    model.setData(inData, header);

    if (format == XFModel::EXPORT_PLAINTEXT) {
        return model.modelToString(XFormats::getXFHeaderStructName(header));
    }

    return XFModel::exportToString(&model, format);
}

QString renderTree(const XBinary::INDATA &inData, XBinary &binary, XBinary::_MEMORY_MAP &memoryMap, XBinary::PDSTRUCT &pdStruct, XBinary::FORMATTYPE format)
{
    XBinary::XFSTRUCT root = {};
    root.pMemoryMap = &memoryMap;
    root.fileType = memoryMap.fileType;
    root.nStructID = 0;
    root.xLoc = XBinary::offsetToLoc(0);
    root.xfType = XBinary::XFTYPE_HEADER;
    root.bIsParent = true;
    root.nCount = -1;

    const QList<XBinary::XFHEADER> headers = binary.getXFHeaders(root, &pdStruct);
    XFTreeModel model;
    model.setData(inData, headers);

    if (format == XBinary::FORMATTYPE_TEXT) {
        return XFTreeModel::treeToString(&model, inData.sFileName);
    }

    return model.toString(format);
}

int processFile(const QString &sFileName, const OutputFormat &format, bool bHasStruct, const QString &sStruct)
{
    if (!QFileInfo::exists(sFileName)) {
        return printError(QString("File not found: %1").arg(sFileName));
    }

    const XBinary::FT fileType = XFormats::getPrefFileType(sFileName, XBinary::FT_FLAG_FORMATS);
    const XBinary::INDATA inData = XFormats::createINDATA(fileType, sFileName);
    auto removeDevice = [&inData](QIODevice *pDevice) { XFormats::removeDevice(pDevice, inData); };
    std::unique_ptr<QIODevice, decltype(removeDevice)> device(XFormats::createDevice(inData), removeDevice);

    if (!device) {
        return printError(QString("Cannot open file: %1").arg(sFileName));
    }

    std::unique_ptr<XBinary> binary(XFormats::createClass(fileType, device.get()));

    if (!binary) {
        return printError(QString("Cannot detect file format: %1").arg(sFileName));
    }

    XBinary::PDSTRUCT pdStruct = XBinary::createPdStruct();
    XBinary::_MEMORY_MAP memoryMap = binary->getMemoryMap(XBinary::MAPMODE_UNKNOWN, &pdStruct);
    QString sOutput;

    if (bHasStruct) {
        const XBinary::XFHEADER header = XFormats::getXFHeaderFromStructName(device.get(), sStruct, inData.bIsImage, inData.nModuleAddress, &pdStruct);

        if (header.fileType == XBinary::FT_UNKNOWN) {
            return printError(QString("Cannot resolve structure: %1").arg(sStruct));
        }

        if (header.xfType == XBinary::XFTYPE_TABLE) {
            XFModel_table model;
            model.setShowPresentation(true);
            sOutput = renderStructure(model, inData, header, format.structure);
        } else {
            XFModel_header model;
            sOutput = renderStructure(model, inData, header, format.structure);
        }
    } else {
        sOutput = renderTree(inData, *binary, memoryMap, pdStruct, format.tree);
    }

    QTextStream(stdout) << sOutput << "\n";
    return 0;
}

}  // namespace

int main(int argc, char *argv[])
{
    configureApplicationIdentity();
    QCoreApplication app(argc, argv);

    QCommandLineParser parser;
    parser.setApplicationDescription(QString("%1 v%2 — console mode: prints a file's structure as a header tree").arg(X_APPLICATIONDISPLAYNAME, X_APPLICATIONVERSION));
    parser.addHelpOption();
    parser.addVersionOption();
    parser.addPositionalArgument("file", "File to analyze");

    QCommandLineOption formatOption(QStringList() << "f"
                                                  << "format",
                                    "Output format: text (default), formatted, xml, json, csv, tsv", "format", "text");
    parser.addOption(formatOption);

    QCommandLineOption structOption(QStringList() << "S"
                                                  << "struct",
                                    "Show a specific structure/table record, e.g. \"ELF32::ELF_SHDR32?type=TABLE&offset=0x00080af0&size=0xf0&rows=0x06\"", "struct");
    parser.addOption(structOption);

    parser.process(app);

    const QStringList listArgs = parser.positionalArguments();

    if (listArgs.count() != 1) {
        QTextStream(stderr) << parser.helpText();
        return 1;
    }

    return processFile(listArgs.first(), parseOutputFormat(parser.value(formatOption)), parser.isSet(structOption), parser.value(structOption));
}
