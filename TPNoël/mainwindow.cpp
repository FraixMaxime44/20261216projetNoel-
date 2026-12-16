/**
 * \file mainwindow.cpp
 * \brief Fichier d'implémentation de la classe mainwindow.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#include "mainwindow.h"
#include "ui_mainwindow.h"

#include <QKeyEvent>
#include <QLabel>
#include <QLayout>
#include <QPixmap>

/** -----------------------------------------------------------
    * \Brief Constructeur de la classe MainWindow.
    * \param parent Un pointeur sur l'objet parent.
*/
MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent),
    m_ui(new Ui::MainWindow),
    m_viesPrec(NB_VIES_DEPART), m_hottePrec(0), m_deposesPrec(0), m_pasPrec(0),
    m_etatPrec(EN_COURS),
    m_dureeImage(16.0)
{
    m_ui->setupUi(this);

    // le clavier doit toujours arriver à la fenêtre (et pas aux boutons)
    setFocusPolicy(Qt::StrongFocus);
    m_ui->pushButtonPause->setFocusPolicy(Qt::NoFocus);
    m_ui->pushButtonRecommencer->setFocusPolicy(Qt::NoFocus);
    m_ui->comboBoxDifficulte->setFocusPolicy(Qt::NoFocus);
    m_ui->checkBoxSapins->setFocusPolicy(Qt::NoFocus);
    m_ui->checkBoxYeti->setFocusPolicy(Qt::NoFocus);

    // la difficulté normale respecte le cahier des charges (lutins : 0,5 s)
    m_ui->comboBoxDifficulte->blockSignals(true);
    m_ui->comboBoxDifficulte->setCurrentIndex(NORMALE);
    m_ui->comboBoxDifficulte->blockSignals(false);

    // tableau de bord dessiné en pixel art (remplace les quatre compteurs texte,
    // qui restent mis à jour mais cachés)
    m_ui->labelHotte->hide();
    m_ui->labelDeposes->hide();
    m_ui->labelVies->hide();
    m_ui->labelPas->hide();
    m_labelTableau = new QLabel(this);
    m_ui->labelTitre->hide();       // le titre est maintenant dessiné (et animé) dans le bandeau
    m_labelTableau->setFixedSize(Rendu::largeur(), 128);
    m_ui->verticalLayout->insertWidget(m_ui->verticalLayout->indexOf(m_ui->labelJeu), m_labelTableau);

    // les commandes (vitesse, sapins, boutons) passent sous la zone de jeu
    m_ui->verticalLayout->removeItem(m_ui->layoutCommandes);
    m_ui->layoutCommandes->setParent(nullptr);
    m_ui->verticalLayout->addLayout(m_ui->layoutCommandes);

    // zone de jeu à la taille de l'image produite par le rendu
    m_ui->labelJeu->setFixedSize(Rendu::largeur(), Rendu::hauteur());

    // fenêtre de taille fixe, ajustée à son contenu
    layout()->setSizeConstraint(QLayout::SetFixedSize);

    statusBar()->showMessage("FLECHES:BOUGER ESPACE:PAUSE R:REJOUER N:NIVEAU SUIVANT V:VUES M:SON");

    connect(&m_moteur, SIGNAL(etatModifie()), this, SLOT(rafraichir()));
    connect(&m_timerAnimation, SIGNAL(timeout()), this, SLOT(animer()));
}

/** -----------------------------------------------------------
    * \Brief Destructeur de la classe MainWindow.
*/
MainWindow::~MainWindow()
{
    delete m_ui;
}

/** -----------------------------------------------------------
    * \Brief Commence une partie et lance l'animation de l'affichage.
*/
void MainWindow::demarrer()
{
    setFocus();
    m_son.demarrer();
    // lance la première partie, avec ou sans yéti selon la case cochée
    m_moteur.setYetiNiveau1(m_ui->checkBoxYeti->isChecked());
    m_timerAnimation.setTimerType(Qt::PreciseTimer);
    m_timerAnimation.start(16);     // environ 60 images par seconde
}

/** -----------------------------------------------------------
    * \Brief Gestion de l'événement "Appui sur une touche".
    * \param event Pointeur sur l'événement survenu.
*/
void MainWindow::keyPressEvent(QKeyEvent *event)
{
    // touche maintenue : au plus un pas toutes les 110 ms (sinon le Père Noël traverse
    // tout le terrain d'un coup) ; un appui normal déplace toujours d'une case
    const int touche = event->key();
    if (touche == Qt::Key_Up || touche == Qt::Key_Down || touche == Qt::Key_Left || touche == Qt::Key_Right)
    {
        if (event->isAutoRepeat() && m_chronoPas.isValid() && m_chronoPas.elapsed() < 110)
            return;
        m_chronoPas.restart();
    }

    switch (event->key())
    {
        case Qt::Key_Up :    m_moteur.deplacerJoueur(HAUT);   break;
        case Qt::Key_Down :  m_moteur.deplacerJoueur(BAS);    break;
        case Qt::Key_Left :  m_moteur.deplacerJoueur(GAUCHE); break;
        case Qt::Key_Right : m_moteur.deplacerJoueur(DROITE); break;
        case Qt::Key_Space :
            if (! event->isAutoRepeat())
                m_moteur.basculerPause();
            break;
        case Qt::Key_R :     m_moteur.nouvellePartie();       break;
        case Qt::Key_N :     m_moteur.niveauSuivant();        break;   // mode infini (après une victoire)
        case Qt::Key_V :     m_rendu.vueSuivante();           break;   // étapes du rendu
        case Qt::Key_M :     m_son.setMuet(! m_son.estMuet()); break;  // son coupé / rétabli
        default :
            QMainWindow::keyPressEvent(event);
    }
}

/** -----------------------------------------------------------
    * \Brief Met à jour les compteurs et les boutons (appelé à chaque changement du jeu).
*/
void MainWindow::rafraichir()
{
    const Niveau & niveau = m_moteur.niveau();
    const Joueur & joueur = niveau.joueur();

    m_ui->labelHotte->setText(QString("HOTTE %1/%2").arg(joueur.nbCadeauxHotte()).arg(CAPACITE_HOTTE));
    m_ui->labelDeposes->setText(QString("DEPOSES %1/%2").arg(niveau.nbDeposes()).arg(NB_CADEAUX));
    m_ui->labelVies->setText(QString("VIES %1/%2").arg(joueur.vies()).arg(NB_VIES_DEPART));
    m_ui->labelPas->setText(QString("PAS %1").arg(joueur.nbPas()));

    switch (m_moteur.etat())
    {
        case EN_COURS :
            m_ui->labelEtat->setText(m_moteur.numeroNiveau() > 1
                                     ? QString("NIVEAU %1").arg(m_moteur.numeroNiveau()) : QString("EN JEU"));
            m_ui->pushButtonPause->setText("PAUSE");
            m_ui->pushButtonPause->setEnabled(true);
            break;
        case EN_PAUSE :
            m_ui->labelEtat->setText("EN PAUSE");
            m_ui->pushButtonPause->setText("REPRENDRE");
            m_ui->pushButtonPause->setEnabled(true);
            break;
        case GAGNEE :
            m_ui->labelEtat->setText("VICTOIRE !");
            m_ui->pushButtonPause->setEnabled(false);
            break;
        case PERDUE :
            m_ui->labelEtat->setText("DEFAITE");
            m_ui->pushButtonPause->setEnabled(false);
            break;
    }

    jouerSons();
}

/** -----------------------------------------------------------
    * \Brief Compare le jeu avec son état précédent pour jouer le bon bruitage.
*/
void MainWindow::jouerSons()
{
    const Niveau & niveau = m_moteur.niveau();
    const Joueur & joueur = niveau.joueur();
    const EtatPartie etat = m_moteur.etat();

    const bool nouvellePartie = joueur.nbPas() < m_pasPrec || niveau.nbDeposes() < m_deposesPrec
            || (etat == EN_COURS && (m_etatPrec == GAGNEE || m_etatPrec == PERDUE));
    if (nouvellePartie)
    {
        m_son.setEnPause(false);
        m_son.setIntensite(m_moteur.numeroNiveau());
        if (m_moteur.numeroNiveau() > 1)
            m_son.jouer(Son::NIVEAU_SUIVANT);
        else
            m_son.relancerMusique();
    }
    else
    {
        if (joueur.vies() < m_viesPrec)                 m_son.jouer(Son::CONTACT);
        else if (niveau.nbDeposes() > m_deposesPrec)    m_son.jouer(Son::DEPOT);
        else if (joueur.nbCadeauxHotte() > m_hottePrec) m_son.jouer(Son::RAMASSAGE);
        else if (joueur.nbPas() > m_pasPrec)            m_son.jouer(Son::PAS);

        if (etat != m_etatPrec)
        {
            if (etat == EN_PAUSE)      { m_son.jouer(Son::PAUSE);   m_son.setEnPause(true); }
            else if (etat == GAGNEE)   m_son.jouer(Son::VICTOIRE);
            else if (etat == PERDUE)   m_son.jouer(Son::DEFAITE);
            else if (m_etatPrec == EN_PAUSE) { m_son.setEnPause(false); m_son.jouer(Son::REPRISE); }
        }
    }

    m_viesPrec = joueur.vies();
    m_hottePrec = joueur.nbCadeauxHotte();
    m_deposesPrec = niveau.nbDeposes();
    m_pasPrec = joueur.nbPas();
    m_etatPrec = etat;
}

/** -----------------------------------------------------------
    * \Brief Affiche l'image suivante (appelé environ 60 fois par seconde).
*/
void MainWindow::animer()
{
    // ordinateur trop lent pour 60 images/s : on passe à 30 images/s (même vitesse de jeu)
    if (m_chronoImage.isValid() && m_timerAnimation.interval() < 30)
    {
        m_dureeImage = m_dureeImage * 0.95 + m_chronoImage.elapsed() * 0.05;
        if (m_dureeImage > 24.0)
        {
            m_rendu.setDoublePas(true);
            m_timerAnimation.start(33);
        }
    }
    m_chronoImage.restart();

    m_ui->labelJeu->setPixmap(QPixmap::fromImage(m_rendu.rendre(m_moteur.niveau(), m_moteur.etat(), m_moteur.numeroNiveau())));
    m_labelTableau->setPixmap(QPixmap::fromImage(m_rendu.rendreTableau(m_moteur.niveau(), m_moteur.numeroNiveau())));
}

/** -----------------------------------------------------------
    * \Brief Clic sur le bouton Pause / Reprendre.
*/
void MainWindow::on_pushButtonPause_clicked()
{
    m_moteur.basculerPause();
    setFocus();
}

/** -----------------------------------------------------------
    * \Brief Clic sur le bouton Recommencer.
*/
void MainWindow::on_pushButtonRecommencer_clicked()
{
    m_moteur.nouvellePartie();
    setFocus();
}

/** -----------------------------------------------------------
    * \Brief Changement de difficulté : la partie recommence.
    * \param index L'indice choisi (0 facile, 1 normal, 2 difficile).
*/
void MainWindow::on_comboBoxDifficulte_currentIndexChanged(int index)
{
    m_moteur.setDifficulte(static_cast<Difficulte>(index));
    setFocus();
}

/** -----------------------------------------------------------
    * \Brief Active ou retire les sapins (obstacles) : la partie recommence.
    * \param actif Vrai pour jouer avec les sapins.
*/
void MainWindow::on_checkBoxSapins_toggled(bool actif)
{
    m_moteur.setSapinsActifs(actif);
    setFocus();
}

/** -----------------------------------------------------------
    * \Brief Ajoute ou retire le yéti du niveau 1 : la partie recommence.
    * \param actif Vrai pour jouer avec un yéti dès le niveau 1.
*/
void MainWindow::on_checkBoxYeti_toggled(bool actif)
{
    m_moteur.setYetiNiveau1(actif);
    setFocus();
}
