/**
 * \file moteurdejeu.h
 * \brief Fichier de déclaration de la classe MoteurDeJeu.
 */

#ifndef MOTEURDEJEU_H
#define MOTEURDEJEU_H

#include "defines.h"
#include "niveau.h"

#include <QObject>
#include <QTimer>

/** -----------------------------------------------------------
    * \Class MoteurDeJeu
    * \Brief Pilote la partie : rythme (timers des cadeaux et des lutins),
    *        état (en cours, pause, victoire, défaite) et difficulté.
    *        Il délègue l'application des règles au Niveau.
*/
class MoteurDeJeu : public QObject
{
    Q_OBJECT

public:
    // Constructeur
    explicit MoteurDeJeu( QObject * parent = nullptr );

    void nouvellePartie();
    void niveauSuivant();
    void basculerPause();
    void deplacerJoueur( Direction direction );
    void setDifficulte( Difficulte difficulte );
    void setSapinsActifs( bool actifs );
    void setYetiNiveau1( bool actif );

    EtatPartie etat() const;
    Difficulte difficulte() const;
    int periodeLutins() const;
    int numeroNiveau() const;
    const Niveau & niveau() const;

signals:
    /** \brief Émis à chaque changement visible (déplacement, état...). */
    void etatModifie();

private slots:
    void tickCadeaux();
    void tickLutins();

private:
    void lancerTimers();
    void arreterTimers();
    void verifierFinDePartie();

    /** \brief Le niveau (terrain, joueur, cadeaux, lutins). */
    Niveau m_niveau;

    /** \brief Timer de déplacement des cadeaux (1 s). */
    QTimer m_timerCadeaux;

    /** \brief Timer de déplacement des lutins (0,5 s en difficulté normale). */
    QTimer m_timerLutins;

    /** \brief État courant de la partie. */
    EtatPartie m_etat;

    /** \brief Difficulté choisie. */
    Difficulte m_difficulte;

    /** \brief Numéro du niveau en mode infini (1 = le jeu du cahier des charges). */
    int m_numeroNiveau;
};

#endif // MOTEURDEJEU_H
