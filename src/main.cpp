#include <QApplication>
#include <QString>

#include "mainwindow.h"

int main(int argc, char* argv[])
{
    // 创建Qt应用程序
    QApplication app(argc, argv);

    // 设置应用程序基本信息
    app.setApplicationName(
        QStringLiteral("RISC-V Pipeline Simulator")
    );

    app.setApplicationVersion(
        QStringLiteral("1.0.0")
    );

    app.setOrganizationName(
        QStringLiteral("RISC-V Lab")
    );

    // 创建主窗口
    MainWindow window;

    // 设置窗口标题
    window.setWindowTitle(
        QStringLiteral("RISC-V 五级流水线模拟器")
    );

    // 设置窗口初始尺寸
    window.resize(1440, 900);

    // 设置窗口最小尺寸
    window.setMinimumSize(1100, 700);

    // 显示主窗口
    window.show();

    // 进入Qt事件循环
    return app.exec();
}
