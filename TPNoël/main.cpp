/**
 * \file main.cpp
 * \brief Fichier d'implémentation de la méthode principale du programme.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#include "mainwindow.h"
#include "utilitaire.h"

#include <QApplication>
#include <QFile>
#include <QFont>
#include <QFontDatabase>
#include <QTimer>

/** -----------------------------------------------------------
    * \Brief Méthode principale du programme.
*/
int main(int argc, char *argv[])
{
    // moteur de polices FreeType : rendu exact de la police pixel sous Windows
    if ( qEnvironmentVariableIsEmpty("QT_QPA_PLATFORM") )
        qputenv("QT_QPA_PLATFORM", "windows:fontengine=freetype");

    // création et paramétrage de l'application
    QApplication a(argc, argv);

    QCoreApplication::setOrganizationName("TpCiel");
    QCoreApplication::setOrganizationDomain("TpCiel.com");
    QCoreApplication::setApplicationName("TPNoel");

    // police "pixel" intégrée dans les ressources
    QFontDatabase::addApplicationFont( Utilitaire::relativeFileName("fonts/PressStart2P-Regular.ttf") );
    QFont policePixel( "Press Start 2P", 8 );
    policePixel.setStyleStrategy( QFont::NoAntialias );    // pixels nets, sans lissage
    QApplication::setFont( policePixel );

    // gestion de la feuille de style (intégrée dans les ressources)
    QFile file( Utilitaire::relativeFileName("stylesheet.qss") );
    if ( file.open(QFile::ReadOnly) )
        a.setStyleSheet( QString::fromUtf8(file.readAll()) );

    // Création de la fenêtre principale
    MainWindow w;
    w.show();
    w.demarrer();

    // si Windows a ouvert la fenêtre réduite dans la barre des tâches, on la ré-affiche
    QTimer::singleShot( 400, &w, [&w]() {
        if ( w.isMinimized() )
            w.showNormal();
        w.raise();
        w.activateWindow();
    } );

    // exécution de l'application
    return a.exec();
}
