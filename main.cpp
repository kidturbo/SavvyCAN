#include "mainwindow.h"
#include <QApplication>
#include <QDateTime>
#include <QDir>
#include <QFile>
#include <QMutex>
#include <QPalette>
#include <QStandardPaths>
#include <QStyleFactory>
#include <QSettings>
#include <QTextStream>

#ifdef Q_OS_WIN
#include <windows.h>
#endif

static QFile g_crashLogFile;
static QMutex g_crashLogMutex;

static QString crashLogPath()
{
    // Put it next to where the user can easily find it: their home directory.
    return QDir(QDir::homePath()).filePath("SavvyCAN_crash.log");
}

static void crashLogWrite(const QString &line)
{
    QMutexLocker locker(&g_crashLogMutex);
    if (!g_crashLogFile.isOpen()) return;
    g_crashLogFile.write(QDateTime::currentDateTime().toString("yyyy-MM-dd HH:mm:ss.zzz ").toUtf8());
    g_crashLogFile.write(line.toUtf8());
    g_crashLogFile.write("\n");
    g_crashLogFile.flush();
}

static void savvyMessageHandler(QtMsgType type, const QMessageLogContext &ctx, const QString &msg)
{
    const char *typeStr = "DBG";
    switch (type) {
        case QtDebugMsg:    typeStr = "DBG"; break;
        case QtInfoMsg:     typeStr = "INF"; break;
        case QtWarningMsg:  typeStr = "WRN"; break;
        case QtCriticalMsg: typeStr = "CRT"; break;
        case QtFatalMsg:    typeStr = "FTL"; break;
    }
    QString out = QString("[%1] %2").arg(typeStr).arg(msg);
    if (ctx.file && *ctx.file) out += QString(" (%1:%2)").arg(ctx.file).arg(ctx.line);
    crashLogWrite(out);
    fprintf(stderr, "%s\n", out.toUtf8().constData());
}

#ifdef Q_OS_WIN
static LONG WINAPI savvyUnhandledExceptionFilter(EXCEPTION_POINTERS *ep)
{
    QString line = QString("UNHANDLED EXCEPTION code=0x%1 addr=0x%2")
        .arg(QString::number(ep->ExceptionRecord->ExceptionCode, 16))
        .arg(QString::number(reinterpret_cast<quintptr>(ep->ExceptionRecord->ExceptionAddress), 16));
    crashLogWrite("================================================================");
    crashLogWrite(line);
    void *frames[32];
    USHORT n = CaptureStackBackTrace(0, 32, frames, nullptr);
    for (USHORT i = 0; i < n; i++)
        crashLogWrite(QString("  frame %1 = 0x%2").arg(i).arg(QString::number(reinterpret_cast<quintptr>(frames[i]), 16)));
    crashLogWrite("================================================================");
    if (g_crashLogFile.isOpen()) g_crashLogFile.flush();
    return EXCEPTION_EXECUTE_HANDLER;
}
#endif

class SavvyCANApplication : public QApplication
{
public:
    MainWindow *mainWindow;

    SavvyCANApplication(int &argc, char **argv) : QApplication(argc, argv)
    {
    }

    bool event(QEvent *event) override
    {
        if (event->type() == QEvent::FileOpen)
        {
            QFileOpenEvent *openEvent = static_cast<QFileOpenEvent *>(event);
            mainWindow->handleDroppedFile(openEvent->file());
        }

        return QApplication::event(event);
    }
};

int main(int argc, char *argv[])
{
    // Open crash log as early as possible so Qt's message handler captures setup messages too.
    g_crashLogFile.setFileName(crashLogPath());
    g_crashLogFile.open(QIODevice::WriteOnly | QIODevice::Append | QIODevice::Text);
    qInstallMessageHandler(savvyMessageHandler);
    crashLogWrite("================ SavvyCAN starting ================");
#ifdef Q_OS_WIN
    SetUnhandledExceptionFilter(savvyUnhandledExceptionFilter);
#endif
#ifdef QT_DEBUG
    //uncomment for verbose debug data in application output
    //qputenv("QT_FATAL_WARNINGS", "1");
    //qSetMessagePattern("Type: %{type}\nProduct Name: %{appname}\nFile: %{file}\nLine: %{line}\nMethod: %{function}\nThreadID: %{threadid}\nThreadPtr: %{qthreadptr}\nMessage: %{message}");
#endif

    SavvyCANApplication a(argc, argv);

    //Add a local path for Qt extensions, to allow for per-application extensions.
    a.addLibraryPath("plugins");

    //These things are used by QSettings to set up setting storage
    a.setOrganizationName("EVTV");
    a.setApplicationName("SavvyCAN");
    a.setOrganizationDomain("evtv.me");
    QSettings::setDefaultFormat(QSettings::IniFormat);

    int theme = QSettings().value("Main/Theme", 0).toInt();
    if (theme == 1 || theme == 2) // Dark or Grey
    {
        a.setStyle(QStyleFactory::create("Fusion"));
        QPalette darkPalette;
        if (theme == 1) // Dark
        {
            darkPalette.setColor(QPalette::Window, QColor(45, 45, 45));
            darkPalette.setColor(QPalette::WindowText, QColor(224, 224, 224));
            darkPalette.setColor(QPalette::Base, QColor(30, 30, 30));
            darkPalette.setColor(QPalette::AlternateBase, QColor(42, 42, 42));
            darkPalette.setColor(QPalette::ToolTipBase, QColor(61, 61, 61));
            darkPalette.setColor(QPalette::ToolTipText, QColor(224, 224, 224));
            darkPalette.setColor(QPalette::Text, QColor(224, 224, 224));
            darkPalette.setColor(QPalette::Button, QColor(61, 61, 61));
            darkPalette.setColor(QPalette::ButtonText, QColor(224, 224, 224));
            darkPalette.setColor(QPalette::BrightText, Qt::red);
            darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
            darkPalette.setColor(QPalette::Highlight, QColor(58, 110, 165));
            darkPalette.setColor(QPalette::HighlightedText, Qt::white);
            darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
            darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
        }
        else // Grey
        {
            darkPalette.setColor(QPalette::Window, QColor(74, 74, 74));
            darkPalette.setColor(QPalette::WindowText, QColor(240, 240, 240));
            darkPalette.setColor(QPalette::Base, QColor(58, 58, 58));
            darkPalette.setColor(QPalette::AlternateBase, QColor(66, 66, 66));
            darkPalette.setColor(QPalette::ToolTipBase, QColor(85, 85, 85));
            darkPalette.setColor(QPalette::ToolTipText, QColor(240, 240, 240));
            darkPalette.setColor(QPalette::Text, QColor(240, 240, 240));
            darkPalette.setColor(QPalette::Button, QColor(85, 85, 85));
            darkPalette.setColor(QPalette::ButtonText, QColor(240, 240, 240));
            darkPalette.setColor(QPalette::BrightText, Qt::red);
            darkPalette.setColor(QPalette::Link, QColor(42, 130, 218));
            darkPalette.setColor(QPalette::Highlight, QColor(58, 110, 165));
            darkPalette.setColor(QPalette::HighlightedText, Qt::white);
            darkPalette.setColor(QPalette::Disabled, QPalette::Text, QColor(128, 128, 128));
            darkPalette.setColor(QPalette::Disabled, QPalette::ButtonText, QColor(128, 128, 128));
        }
        a.setPalette(darkPalette);
    }

    a.mainWindow = new MainWindow();

    QSettings settings;
    int fontSize = settings.value("Main/FontSize", 9).toUInt();
    QFont sysFont = QFont(); //get default font
    sysFont.setPointSize(fontSize);
    a.setFont(sysFont);

    a.mainWindow->show();

    int retCode = a.exec();
    
    delete a.mainWindow; a.mainWindow = NULL;
    
    return retCode;
}
