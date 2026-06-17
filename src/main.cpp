#include "MainWindow.h"

#include <QApplication>
#include <QFont>
#include <QIcon>
#include <QStyleFactory>
#include <QTextCodec>

int main(int argc, char *argv[])
{
    QTextCodec::setCodecForLocale(QTextCodec::codecForName("UTF-8"));

    QApplication app(argc, argv);
    app.setApplicationName("SecureTXT");
    app.setOrganizationName("SecureTXT");
    app.setStyle(QStyleFactory::create("Fusion"));
    QFont::insertSubstitution("Consolas", "Microsoft YaHei UI");
    QFont::insertSubstitution("Cascadia Mono", "Microsoft YaHei UI");
    app.setFont(QFont("Microsoft YaHei", 10));
    app.setWindowIcon(QIcon(":/icons/app.png"));

    MainWindow window;
    window.setWindowIcon(QIcon(":/icons/app.png"));
    window.show();
    return app.exec();
}
