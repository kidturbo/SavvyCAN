#include "mainwindow.h"
#include <QApplication>
#include <QPalette>
#include <QStyleFactory>
#include <QSettings>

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
