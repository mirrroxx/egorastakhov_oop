#include <QCoreApplication>
#include <gtest/gtest.h>

int main(int argc, char** argv) {
    // Qt ищет драйвер QSQLITE после инициализации приложения. Окно для тестов не нужно.
    QCoreApplication app(argc, argv);
    testing::InitGoogleTest(&argc, argv);
    return RUN_ALL_TESTS();
}
