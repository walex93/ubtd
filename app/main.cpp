#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQuickView>
#include <QQmlContext>

#include "adapter.h"
#include "obexd.h"
#include "bttransfer.h"
#include "filebrowser.h"

int main(int argc, char *argv[])
{
    QGuiApplication app(argc, argv);
    app.setApplicationName("ubtd.walex93");

    Adapter adapter;
    Obexd obexd;
    FileBrowser fileBrowser;

    QQuickView view;
    view.rootContext()->setContextProperty("obexd", &obexd);
    view.rootContext()->setContextProperty("fileBrowser", &fileBrowser);
    qmlRegisterUncreatableType<Transfer>("ubtd", 1, 0, "Transfer", "get them from obexd");
    qmlRegisterType<BtTransfer>("ubtd", 1, 0, "BtTransfer");

    view.setSource(QUrl(QStringLiteral("qrc:///Main.qml")));
    view.setResizeMode(QQuickView::SizeRootObjectToView);
    view.show();
    return app.exec();
}
