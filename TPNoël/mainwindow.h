/**
 * \file mainwindow.h
 * \brief Fichier de déclaration de la classe mainwindow.
 * \author Sébastien Angibaud (modifié par le binôme)
 */

#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include "moteurdejeu.h"
#include "rendu.h"
#include "son.h"

#include <QElapsedTimer>
#include <QLabel>
#include <QMainWindow>
#include <QTimer>

namespace Ui {
class MainWindow;
}

/** -----------------------------------------------------------
    * \Class MainWindow
    * \Brief Fenêtre principale : transmet le clavier et les boutons au moteur,
    *        affiche les compteurs et l'image fabriquée par le Rendu.
*/
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    // constructeur et destructeur
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    void demarrer();

protected:
    // gestion des événements clavier
    void keyPressEvent(QKeyEvent *event);

private slots:
    // gestion des événements des composants de la fenêtre
    void rafraichir();
    void animer();
    void on_pushButtonPause_clicked();
    void on_pushButtonRecommencer_clicked();
    void on_comboBoxDifficulte_currentIndexChanged(int index);
    void on_checkBoxSapins_toggled(bool actif);
    void on_checkBoxYeti_toggled(bool actif);

private:
    /** \brief Un pointeur sur un Ui::MainWindow correspondant à l'ensemble de la fenêtre. */
    Ui::MainWindow *m_ui;

    /** \brief Le moteur du jeu (règles et rythme). */
    MoteurDeJeu m_moteur;

    /** \brief Le rendu graphique (pixel art, lumière, bloom). */
    Rendu m_rendu;

    /** \brief Tableau de bord en pixel art (vies, hotte, cadeaux déposés, pas). */
    QLabel * m_labelTableau;

    /** \brief Musique et bruitages, fabriqués par le programme (aucun fichier audio). */
    Son m_son;

    /** \brief Valeurs précédentes, pour déclencher les bruitages au bon moment. */
    int m_viesPrec, m_hottePrec, m_deposesPrec, m_pasPrec;
    EtatPartie m_etatPrec;

    void jouerSons();

    /** \brief Mesure de la durée d'une image (pour s'adapter à un ordinateur lent). */
    QElapsedTimer m_chronoImage;
    double m_dureeImage;

    /** \brief Temps écoulé depuis le dernier pas (limite la vitesse quand une flèche reste appuyée). */
    QElapsedTimer m_chronoPas;

    /** \brief Timer d'animation de l'affichage (environ 60 images/s). */
    QTimer m_timerAnimation;
};

#endif // MAINWINDOW_H
