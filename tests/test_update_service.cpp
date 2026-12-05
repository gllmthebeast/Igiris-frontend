// Ce que ce test verrouille : quand l'outil de mise à jour n'est trouvé NULLE PART,
// l'interface doit dire OÙ elle a cherché.
//
// Constaté à l'écran, dans la racine Batocera 43.1 montée, avec le binaire copié seul —
// c'est exactement l'installation « port » du §7.1.2, où l'on dépose le binaire sans son
// dossier tools/. Le bandeau affichait :
//
//     outil de mise à jour introuvable :
//
// et rien après les deux-points, parce que le chemin interpolé était vide. Un message qui
// s'interrompt ainsi n'est pas une erreur verbatim (§15) : c'est une erreur avalée, et sur
// un appareil sans clavier c'est la seule piste dont dispose l'utilisateur.

#include "ui/UpdateService.h"

#include <QtTest>

using igiris::ui::UpdateService;

class TestUpdateService : public QObject
{
    Q_OBJECT

private slots:
    // Le cas qui a produit le message tronqué : aucun script trouvé, mais des emplacements
    // fouillés. Ils doivent tous se retrouver dans le message.
    void introuvable_dit_ou_il_a_cherche()
    {
        UpdateService      s;
        const QStringList  cherches{ QStringLiteral("/userdata/system/igiris/fetch-export.sh"),
                                    QStringLiteral("/userdata/system/igiris/../tools/fetch-export.sh") };
        s.setPaths(QString(), QDir::tempPath());
        s.setSearchedPaths(cherches);
        s.update();

        const QString msg = s.status();
        QVERIFY2(!msg.trimmed().endsWith(QLatin1Char(':')),
                 qPrintable(QStringLiteral("message tronqué : « %1 »").arg(msg)));
        for (const QString &c : cherches)
            QVERIFY2(msg.contains(c), qPrintable(QStringLiteral("« %1 » absent de « %2 »")
                                                     .arg(c, msg)));
    }

    // Sans emplacements fournis non plus, le message doit rester une phrase complète.
    void introuvable_sans_emplacements_reste_lisible()
    {
        UpdateService s;
        s.setPaths(QString(), QDir::tempPath());
        s.update();
        QVERIFY(!s.status().isEmpty());
        QVERIFY(!s.status().trimmed().endsWith(QLatin1Char(':')));
    }

    // Et le cas d'un chemin FOURNI mais absent du disque n'a pas changé : c'est lui qu'on
    // nomme, pas la liste des emplacements fouillés.
    void chemin_donne_mais_absent_est_nomme_tel_quel()
    {
        const QString absent = QDir(QDir::tempPath()).filePath(
            QStringLiteral("igiris-ce-fichier-n-existe-pas.sh"));
        UpdateService s;
        s.setPaths(absent, QDir::tempPath());
        s.setSearchedPaths({ QStringLiteral("/un/autre/endroit") });
        s.update();
        QVERIFY(s.status().contains(absent));
        QVERIFY(!s.status().contains(QStringLiteral("/un/autre/endroit")));
    }
};

QTEST_MAIN(TestUpdateService)
#include "test_update_service.moc"
