// Verifie l'attribution automatique des ports sur la pile reseau reelle.
#include "morfbeacon/PortAllocator.h"
#include <QCoreApplication>
#include <QTemporaryDir>
#include <cstdio>

#define CHECK(c) do { if (!(c)) { std::printf("FAIL line %d: %s\n", __LINE__, #c); return 1; } } while (0)

int main(int argc, char** argv) {
    QCoreApplication app(argc, argv);
    using morfbeacon::listenPreferred;
    const QHostAddress any(QHostAddress::LocalHost);   // boucle locale : aucune alerte pare-feu
    QTemporaryDir dir;
    const QString memory = dir.filePath("port");

    QTcpServer first, second, third;
    CHECK(listenPreferred(first, any, 9150));
    CHECK(first.serverPort() == 9150);
    // Port occupe : un autre port libre de la plage, jamais le meme ni la base.
    CHECK(listenPreferred(second, any, 9150, memory));
    CHECK(second.serverPort() != 9150);
    CHECK(second.serverPort() >= morfbeacon::kFirstAutoPort);
    // Stabilite : le port obtenu est repris au redemarrage, meme si le prefere s'est libere.
    const quint16 kept = second.serverPort();
    first.close();
    second.close();
    CHECK(listenPreferred(third, any, 9150, memory));
    CHECK(third.serverPort() == kept);
    std::printf("port-allocator: OK\n");
    return 0;
}
