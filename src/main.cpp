#include "app/App.h"
#include "ui/Windows.h"

#include <QApplication>
#include <QEventLoop>
#include <QMessageBox>
#include <QStyle>
#include <QStyleHints>
#include <QStyleFactory>

#include <memory>

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setApplicationName("SportoKlubas");
    QApplication::setOrganizationName("SportoKlubas");
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
    QApplication::setPalette(QApplication::style()->standardPalette());
    QApplication::setQuitOnLastWindowClosed(false);

    std::unique_ptr<AppContext> context;
    try {
        context = std::make_unique<AppContext>(AppContext::defaultDatabasePath());
    } catch (const AppException& e) {
        QMessageBox::critical(nullptr, "Klaida", "Nepavyko atidaryti duomenų bazės.\n\n" + e.userMessage());
        return 1;
    }

    Session session;
    while (true) {
        LoginDialog login(*context);
        if (login.exec() != QDialog::Accepted)
            break;

        session.start(login.user());
        std::unique_ptr<RoleWindow> window = RoleWindow::create(*context, session.user());

        QEventLoop loop;
        QObject::connect(window.get(), &RoleWindow::closed, &loop, &QEventLoop::quit);
        window->show();
        loop.exec();

        const bool backToLogin = window->logoutRequested();
        window.reset();
        session.end();
        if (!backToLogin)
            break;
    }
    return 0;
}
