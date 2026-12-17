#include <QApplication>
#include "GameWidget.h"

int main(int argc, char* argv[]) {
    QApplication app(argc, argv);

    GameWidget game;
    game.setWindowTitle("Geometric Gun");
    game.resize(1000, 700);
    if (game.wantsFullscreen())
        game.showFullScreen();
    else
        game.show();

    return app.exec();
}
