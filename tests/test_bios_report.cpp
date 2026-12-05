// Ce que ce test verrouille : la lecture du rapport de BIOS de l'hôte (§1, responsabilité 7).
//
// Le format vient de l'outil de la distribution, pas de nous :
//
//     > psx
//     MISSING 924e392ed05558ffdb115408c263dccf bios/scph1001.bin
//
// On ne le choisit donc pas, et on ne peut pas le corriger : on peut seulement refuser de
// le deviner. Chaque cas ci-dessous est une façon dont un découpage naïf se tromperait
// SANS erreur — et une information fausse sur un BIOS envoie l'utilisateur chercher un
// fichier qu'il possède, ou croire qu'il en manque un qu'il a.

#include "platform/BatoceraAdapter.h"

#include <QtTest>

using igiris::platform::BatoceraAdapter;
using igiris::platform::MissingBios;

class TestBiosReport : public QObject
{
    Q_OBJECT

private slots:
    void rapport_nominal_deux_systemes()
    {
        const QString rapport = QStringLiteral(
            "> psx\n"
            "MISSING 924e392ed05558ffdb115408c263dccf bios/scph1001.bin\n"
            "> saturn\n"
            "MISSING af5828fdff51384f99b3c4926be27762 bios/sega_101.bin\n");

        const auto r = BatoceraAdapter::parseBiosReport(rapport);
        QCOMPARE(r.size(), 2);
        QCOMPARE(r.at(0).system, QStringLiteral("psx"));
        QCOMPARE(r.at(0).file, QStringLiteral("bios/scph1001.bin"));
        QCOMPARE(r.at(0).expectedMd5,
                 QStringList{ QStringLiteral("924e392ed05558ffdb115408c263dccf") });
        QCOMPARE(r.at(0).issue, MissingBios::Issue::Absent);
        QCOMPARE(r.at(1).system, QStringLiteral("saturn"));
    }

    // Les deux états que l'hôte distingue. Les aplatir en « manquant » ferait chercher un
    // fichier déjà présent — c'est la distinction qui porte l'information utile.
    void absent_et_empreinte_qui_ne_correspond_pas_ne_se_confondent_pas()
    {
        const QString rapport = QStringLiteral(
            "> dreamcast\n"
            "MISSING  e10c53c2f8b90bab96ead2d368858623 bios/dc_boot.bin\n"
            "UNTESTED 0a93f7940c455905bea6e392dfde92a4 bios/dc_flash.bin\n");

        const auto r = BatoceraAdapter::parseBiosReport(rapport);
        QCOMPARE(r.size(), 2);
        QCOMPARE(r.at(0).issue, MissingBios::Issue::Absent);
        QCOMPARE(r.at(1).issue, MissingBios::Issue::Mismatch);
        QCOMPARE(r.at(1).file, QStringLiteral("bios/dc_flash.bin"));
    }

    // L'outil imprime « - » quand il n'a pas d'empreinte à annoncer. Le recopier ferait
    // afficher un tiret à la place d'un MD5.
    void tiret_n_est_pas_une_empreinte()
    {
        const auto r = BatoceraAdapter::parseBiosReport(
            QStringLiteral("> adam\nMISSING - bios/adam.zip\n"));
        QCOMPARE(r.size(), 1);
        QVERIFY(r.at(0).expectedMd5.isEmpty());
        QCOMPARE(r.at(0).file, QStringLiteral("bios/adam.zip"));
    }

    // ⚠️ DEUX champs de largeur variable se suivent. Ces deux cas EXISTENT dans les
    // données de l'hôte, ils ne sont pas inventés pour le test :
    //
    //   • « bios/Machines/COL - ColecoVision/coleco.rom » — un chemin à espaces, relevé
    //     dans la table de l'image 44 ;
    //   • « a or b » — l'hôte 44 imprime TOUTES les empreintes acceptées, là où la 43.1
    //     n'en imprimait qu'une. Constaté en exerçant le cas sur l'image, et c'est ce
    //     qui a cassé la première version de ce parser : « or <md5> » atterrissait dans
    //     le nom de fichier.
    //
    // Un découpage sur le deuxième espace casse le second cas ; prendre le dernier mot
    // casse le premier. Seule la règle « consommer les empreintes en tête » tient les deux.
    void chemin_avec_espaces_n_est_pas_tronque()
    {
        const auto r = BatoceraAdapter::parseBiosReport(QStringLiteral(
            "> colecovision\n"
            "MISSING 2c66f5911e5b42b8ebe113403548eee7 "
            "bios/Machines/COL - ColecoVision/coleco.rom\n"));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).file,
                 QStringLiteral("bios/Machines/COL - ColecoVision/coleco.rom"));
    }

    void plusieurs_empreintes_acceptees_ne_polluent_pas_le_chemin()
    {
        const auto r = BatoceraAdapter::parseBiosReport(QStringLiteral(
            "> psx\n"
            "UNTESTED dc2b9bf8da62ec93e868cfd29f0d067d or 924e392ed05558ffdb115408c263dccf "
            "bios/scph1001.bin\n"));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).file, QStringLiteral("bios/scph1001.bin"));
        QCOMPARE(r.at(0).expectedMd5.size(), 2);
        QCOMPARE(r.at(0).expectedMd5.first(),
                 QStringLiteral("dc2b9bf8da62ec93e868cfd29f0d067d"));
        QCOMPARE(r.at(0).issue, MissingBios::Issue::Mismatch);
    }

    // Et les deux pièges ENSEMBLE, parce que rien n'interdit qu'ils se croisent.
    void plusieurs_empreintes_ET_chemin_a_espaces()
    {
        const auto r = BatoceraAdapter::parseBiosReport(QStringLiteral(
            "> colecovision\n"
            "UNTESTED 2c66f5911e5b42b8ebe113403548eee7 or 4fe4f6800076ea3d897d4285653447bd "
            "bios/Machines/COL - ColecoVision/coleco.rom\n"));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).expectedMd5.size(), 2);
        QCOMPARE(r.at(0).file,
                 QStringLiteral("bios/Machines/COL - ColecoVision/coleco.rom"));
    }

    // Une ligne sans chemin ne désigne aucun fichier : elle ne doit pas produire d'entrée
    // au chemin vide, que l'interface afficherait comme un BIOS sans nom.
    void ligne_sans_chemin_ne_produit_rien()
    {
        QVERIFY(BatoceraAdapter::parseBiosReport(
                    QStringLiteral("> psx\nMISSING 924e392ed05558ffdb115408c263dccf\n"))
                    .isEmpty());
    }

    // « No missing bios » : rien ne manque, et ce n'est PAS une erreur de lecture.
    void rien_ne_manque_rend_une_liste_vide()
    {
        QVERIFY(BatoceraAdapter::parseBiosReport(QStringLiteral("No missing bios\n")).isEmpty());
        QVERIFY(BatoceraAdapter::parseBiosReport(QString()).isEmpty());
    }

    // Une ligne d'état sans système ne s'attribue à personne : la rattacher au hasard
    // accuserait un système innocent.
    // ⚠️ Les empreintes de ces fixtures font 32 hexadécimaux, comme les vraies. Les
    // premières versions de ce test écrivaient « abc » : le parser les prenait pour le
    // début du chemin — à juste titre — et le test échouait sur sa propre invention.
    // Un faux qui ne reproduit pas la contrainte de l'original ne prouve rien (§7.1.1).
    void ligne_orpheline_est_ignoree()
    {
        const auto r = BatoceraAdapter::parseBiosReport(
            QStringLiteral("MISSING 00000000000000000000000000000000 bios/perdu.bin\n"
                           "> psx\n"
                           "MISSING 924e392ed05558ffdb115408c263dccf bios/vrai.bin\n"));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).system, QStringLiteral("psx"));
        QCOMPARE(r.at(0).file, QStringLiteral("bios/vrai.bin"));
    }

    // Une version future de l'hôte peut ajouter une ligne ou un état. Ça ne doit pas faire
    // disparaître les systèmes déjà lus — la règle « additif = on ignore ce qu'on ne
    // connaît pas » est la même que pour le schéma de l'export (§2).
    void ce_qui_n_est_pas_reconnu_ne_fait_pas_perdre_le_reste()
    {
        const auto r = BatoceraAdapter::parseBiosReport(QStringLiteral(
            "Checking bios files...\n"
            "> psx\n"
            "FUTURSTATUT 11111111111111111111111111111111 bios/nouveau.bin\n"
            "MISSING 924e392ed05558ffdb115408c263dccf bios/scph1001.bin\n"
            "trop court\n"));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).file, QStringLiteral("bios/scph1001.bin"));
    }

    // Sans vérificateur sous la racine donnée, la capacité n'est PAS déclarée et l'erreur
    // est explicite. Se taire laisserait croire qu'aucun BIOS ne manque (§15).
    void sans_verificateur_la_capacite_n_est_pas_declaree()
    {
        QTemporaryDir vide;
        QVERIFY(vide.isValid());
        // Les marqueurs de détection, pour que l'adaptateur s'estime chez lui sans pour
        // autant disposer de l'outil.
        QVERIFY(QDir(vide.path()).mkpath(QStringLiteral("usr/share/batocera")));
        QVERIFY(QDir(vide.path()).mkpath(QStringLiteral("userdata/system")));

        BatoceraAdapter a(vide.path());
        QVERIFY(!a.supports(igiris::platform::Capability::BiosCheck));

        QString erreur;
        QVERIFY(a.missingBios(&erreur).isEmpty());
        QVERIFY2(!erreur.isEmpty(), "un vérificateur absent doit se DIRE, pas se taire");
        QVERIFY(erreur.contains(QStringLiteral("batocera-systems")));
    }

    // Et avec un vérificateur présent : la capacité est déclarée, et sa sortie est lue.
    void avec_verificateur_la_capacite_est_declaree_et_la_sortie_lue()
    {
        QTemporaryDir racine;
        QVERIFY(racine.isValid());
        QDir d(racine.path());
        QVERIFY(d.mkpath(QStringLiteral("usr/bin")));
        QVERIFY(d.mkpath(QStringLiteral("usr/share/batocera")));
        QVERIFY(d.mkpath(QStringLiteral("userdata/system")));

        const QString faux = d.filePath(QStringLiteral("usr/bin/batocera-systems"));
        QFile f(faux);
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\necho '> psx'\n"
                "echo 'MISSING 924e392ed05558ffdb115408c263dccf bios/scph1001.bin'\n");
        f.close();
        QVERIFY(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                 | QFileDevice::ExeOwner));

        BatoceraAdapter a(racine.path());
        QVERIFY(a.supports(igiris::platform::Capability::BiosCheck));

        QString    erreur;
        const auto r = a.missingBios(&erreur);
        QVERIFY2(erreur.isEmpty(), qPrintable(erreur));
        QCOMPARE(r.size(), 1);
        QCOMPARE(r.at(0).system, QStringLiteral("psx"));
    }

    // Un vérificateur qui ÉCHOUE ne doit jamais se lire comme « aucun BIOS ne manque ».
    // C'est la même faute que le filtre de langue qui renvoyait le catalogue entier (§8) :
    // l'absence de résultat y paraissait un résultat.
    void un_verificateur_en_panne_le_dit()
    {
        QTemporaryDir racine;
        QVERIFY(racine.isValid());
        QDir d(racine.path());
        QVERIFY(d.mkpath(QStringLiteral("usr/bin")));
        QVERIFY(d.mkpath(QStringLiteral("usr/share/batocera")));
        QVERIFY(d.mkpath(QStringLiteral("userdata/system")));

        QFile f(d.filePath(QStringLiteral("usr/bin/batocera-systems")));
        QVERIFY(f.open(QIODevice::WriteOnly));
        f.write("#!/bin/sh\necho 'base de BIOS illisible' >&2\nexit 3\n");
        f.close();
        QVERIFY(f.setPermissions(QFileDevice::ReadOwner | QFileDevice::WriteOwner
                                 | QFileDevice::ExeOwner));

        BatoceraAdapter a(racine.path());
        QString         erreur;
        QVERIFY(a.missingBios(&erreur).isEmpty());
        QVERIFY(!erreur.isEmpty());
        // Le message de l'outil est recopié VERBATIM (§15) : c'est lui qui dit pourquoi.
        QVERIFY2(erreur.contains(QStringLiteral("base de BIOS illisible")),
                 qPrintable(erreur));
        QVERIFY(erreur.contains(QStringLiteral("3")));
    }
};

QTEST_MAIN(TestBiosReport)
#include "test_bios_report.moc"
