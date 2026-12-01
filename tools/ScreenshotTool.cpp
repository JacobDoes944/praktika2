#include "app/App.h"
#include "ui/Windows.h"
#include "ui/Dialogs.h"

#include <QApplication>
#include <QComboBox>
#include <QDir>
#include <QListWidget>
#include <QPixmap>
#include <QStyle>
#include <QStyleHints>
#include <QStyleFactory>
#include <QTabWidget>
#include <cstdio>

static QString g_dir;
static int g_count = 0;

static void settle()
{
    for (int i = 0; i < 5; ++i)
        QApplication::processEvents();
}

static void save(QWidget* w, const QString& name)
{
    w->setAttribute(Qt::WA_DontShowOnScreen);
    w->show();
    settle();
    const QString path = QDir(g_dir).filePath(name + ".png");
    const bool ok = w->grab().save(path);
    std::printf("%s %s\n", ok ? "OK  " : "FAIL", qPrintable(path));
    g_count += ok;
}

static void windowShots(AppContext& ctx, const char* user, const char* password, const QString& prefix)
{
    auto account = ctx.auth().login(QString::fromUtf8(user), QString::fromUtf8(password));
    auto window = RoleWindow::create(ctx, account);
    window->resize(1250, 640);
    window->setAttribute(Qt::WA_DontShowOnScreen);
    window->show();
    auto* tabs = window->findChild<QTabWidget*>();
    for (int i = 0; i < tabs->count(); ++i) {
        tabs->setCurrentIndex(i);
        settle();
        save(window.get(), QString("%1_%2").arg(prefix).arg(i + 1));
    }
}

int main(int argc, char* argv[])
{
    QApplication app(argc, argv);
    QApplication::setStyle(QStyleFactory::create("Fusion"));
    QGuiApplication::styleHints()->setColorScheme(Qt::ColorScheme::Light);
    QApplication::setPalette(QApplication::style()->standardPalette());
    g_dir = argc > 1 ? QString::fromLocal8Bit(argv[1]) : QDir::currentPath();
    QDir().mkpath(g_dir);

    AppContext ctx(QStringLiteral(":memory:"));

    { LoginDialog d(ctx); save(&d, "01_prisijungimas"); }
    { RegisterDialog d(ctx); save(&d, "02_registracija"); }

    windowShots(ctx, "admin", "Admin123!", "10_admin");
    windowShots(ctx, "vadybininkas", "Vadyb123!", "20_vadybininkas");
    windowShots(ctx, "jonas", "Narys123!", "30_narys");

    auto manager = ctx.auth().login("vadybininkas", "Vadyb123!");
    {
        SubscriptionDialog d(ctx, *manager, 4);
        auto combos = d.findChildren<QComboBox*>();
        if (combos.size() > 1)
            combos[1]->setCurrentIndex(combos[1]->findData(1));
        if (auto* list = d.findChild<QListWidget*>())
            list->item(0)->setCheckState(Qt::Checked);
        save(&d, "40_nauja_naryste");
    }
    {
        SubscriptionDialog d(ctx, *manager, 5);
        save(&d, "41_naryste_netinkamas_narys");
    }
    {
        auto sub = ctx.subscriptions().findById(*manager, 2);
        CompleteSubscriptionDialog d(ctx, *manager, *sub, "Nr. 2, Agnė Kazlauskaitė");
        save(&d, "42_uzbaigimas");
    }
    {
        auto member = ctx.members().getById(*manager, 5);
        MemberDialog d(member.get());
        save(&d, "43_nario_redagavimas");
    }
    {
        auto plan = ctx.plans().getById(5);
        PlanDialog d(plan.get());
        save(&d, "44_plano_redagavimas");
    }

    std::printf("Išsaugota nuotraukų: %d\n", g_count);
    return g_count > 0 ? 0 : 1;
}
