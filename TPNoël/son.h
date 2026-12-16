/**
 * \file son.h
 * \brief Moteur audio procédural du jeu (musique + bruitages), sans aucun fichier son.
 *
 * Principe de la synthèse (style console NES, « puce sonore ») :
 *  - Tout est calculé échantillon par échantillon à 44 100 Hz, en stéréo 16 bits.
 *  - Quatre « canaux » musicaux comme sur la NES :
 *      2 ondes carrées (rapport cyclique 12,5 %, 25 % ou 50 %) pour la mélodie,
 *      1 onde triangle quantifiée sur 16 niveaux pour la basse,
 *      1 générateur de bruit (registre à décalage LFSR 15 bits) pour la percussion.
 *  - Chaque note possède une enveloppe ADSR (Attaque, Déclin, Maintien, Relâche)
 *    qui donne sa forme au volume dans le temps.
 *  - Un petit séquenceur (« tracker ») lit une partition stockée sous forme de
 *    tableaux de notes MIDI (une case = une croche) et déclenche les notes.
 *  - Un écho stéréo (ligne à retard avec réinjection filtrée) ajoute de l'ambiance.
 *  - Un filtre passe-bas assourdit la musique pendant la pause.
 *  - Un limiteur doux (tangente hyperbolique) garantit que le son ne sature jamais.
 *
 * Musique : thèmes du domaine public uniquement — « Carol of the Bells »
 * (Shchedryk, M. Leontovych, 1914) et « God Rest Ye Merry Gentlemen » (trad.),
 * arrangés en sol mineur ; fanfare de victoire : « Jingle Bells » (J. Pierpont, 1857).
 *
 * La sortie audio (QAudioOutput) tourne dans un QThread dédié : le rendu du jeu
 * dans le thread principal ne peut donc pas faire « hoqueter » le son.
 * Toutes les données partagées sont protégées par un QMutex.
 */
#ifndef SON_H
#define SON_H

#include <QObject>
#include <QMutex>
#include <vector>
#include <random>

class QThread;
class QAudioOutput;
class FluxAudio;

/**
 * \brief Synthétiseur logiciel : musique d'ambiance et effets sonores du jeu.
 */
class Son : public QObject
{
    Q_OBJECT
public:
    /** \brief Liste des effets sonores disponibles. */
    enum Effet { PAS, RAMASSAGE, HOTTE_PLEINE, DEPOT, CONTACT, VICTOIRE, DEFAITE, PAUSE, REPRISE, NIVEAU_SUIVANT };

    /** \brief Construit le synthétiseur (aucun périphérique n'est ouvert ici). */
    explicit Son(QObject *parent = nullptr);
    /** \brief Arrête proprement le thread audio. */
    ~Son();

    /** \brief Ouvre la sortie audio et lance la musique (sans effet si aucun périphérique). */
    void demarrer();
    /** \brief Déclenche un effet sonore (latence d'environ 50 ms). */
    void jouer(Effet effet);
    /** \brief Active ou coupe la musique (les effets restent audibles). */
    void setMusiqueActive(bool actif);
    /** \brief Jeu en pause : musique assourdie (passe-bas) et moins forte. */
    void setEnPause(bool pause);
    /** \brief Coupe (ou rétablit) tout le son. */
    void setMuet(bool muet);
    /** \brief Indique si le son est coupé. */
    bool estMuet() const;
    /** \brief Niveau 1..n : plus le niveau est haut, plus le tempo est rapide. */
    void setIntensite(int niveau);
    /** \brief Relance la musique depuis le début (après victoire / défaite). */
    void relancerMusique();
    /**
     * \brief Calcule nbTrames trames stéréo 16 bits entrelacées (G, D, G, D...).
     * Utilisé par la sortie audio et pour les tests hors ligne.
     */
    void generer(qint16 *tampon, int nbTrames);

private:
    /** \brief Forme d'onde d'une voix. */
    enum Forme { CARRE, TRIANGLE, BRUIT };

    /** \brief Une voix du synthétiseur : un oscillateur + son enveloppe ADSR. */
    struct Voix {
        int forme = CARRE;          ///< forme d'onde
        double freq = 440.0;        ///< fréquence courante (Hz)
        double phase = 0.0;         ///< position dans la période (0..1)
        double rapport = 0.5;       ///< rapport cyclique de l'onde carrée
        double volume = 0.0;        ///< volume maximal
        double pan = 0.0;           ///< panoramique : -1 gauche, +1 droite
        double multGlisse = 1.0;    ///< multiplicateur de fréquence par échantillon (glissando)
        double vibrato = 0.0;       ///< profondeur du vibrato (demi-tons)
        double attaque = 0.005;     ///< durée de l'attaque (s)
        double declin = 0.1;        ///< durée du déclin (s)
        double maintien = 0.5;      ///< niveau de maintien (0..1)
        double relache = 0.1;       ///< durée de la relâche (s)
        double duree = -1.0;        ///< relâche automatique après cette durée (<0 : jamais)
        double age = 0.0;           ///< temps écoulé depuis le début de la note (s)
        double niveau = 0.0;        ///< niveau actuel de l'enveloppe
        double niveauRelache = 0.0; ///< niveau au moment de la relâche
        double ageRelache = 0.0;    ///< temps écoulé depuis la relâche (s)
        bool active = false;        ///< la voix produit-elle du son ?
        bool relachee = false;      ///< la note est-elle en phase de relâche ?
        int retard = 0;             ///< nombre d'échantillons à attendre avant de démarrer
        quint16 lfsr = 1;           ///< registre du générateur de bruit
        double compteurBruit = 0.0; ///< horloge du générateur de bruit
    };

    double calculerVoix(Voix &v);
    void avancerSequenceur();
    void declencherNoteMusique(int canal, int note);
    void declencherPercussion(int type);
    void ajouterMesure(std::vector<int> p1, std::vector<int> p2, std::vector<int> basse, std::vector<int> perc);
    void composerMusique();
    void ajouterNoteEffet(int forme, double freq, double debut, double duree, double volume,
                          double rapport = 0.5, double pan = 0.0, double glisse = 0.0, double vibrato = 0.0);
    void relancerMusiqueSansVerrou();
    double hasard(double min, double max);
    static double frequenceMidi(double note);

    mutable QMutex m_mutex;             ///< protège tout l'état du synthétiseur
    QThread *m_fil;                     ///< thread dédié à la sortie audio
    QObject *m_contexte;                ///< objet vivant dans le thread audio
    FluxAudio *m_flux;                  ///< source de données lue par QAudioOutput
    QAudioOutput *m_sortie;             ///< sortie audio (créée dans le thread audio)

    std::vector<int> m_pistes[4];       ///< partition : 2 carrés, triangle, bruit
    int m_pas;                          ///< position courante dans la partition
    double m_compteurPas;               ///< échantillons restants avant la croche suivante
    double m_facteurTempo;              ///< accélération selon le niveau
    Voix m_voixMusique[4];              ///< voix des quatre canaux musicaux
    std::vector<Voix> m_voixEffets;     ///< voix des effets sonores

    bool m_musiqueActive;               ///< musique autorisée par le joueur
    bool m_musiqueSuspendue;            ///< musique coupée après victoire / défaite
    bool m_enPause;                     ///< jeu en pause
    bool m_muet;                        ///< tout le son est coupé
    double m_gainMusique;               ///< gain lissé de la musique
    double m_gainMaitre;                ///< gain lissé général
    double m_coefFiltre;                ///< coefficient lissé du passe-bas de pause
    double m_filtreG, m_filtreD;        ///< mémoire du passe-bas
    std::vector<float> m_echoG, m_echoD; ///< lignes à retard de l'écho
    int m_posEcho;                      ///< position d'écriture dans l'écho
    double m_amortiG, m_amortiD;        ///< passe-bas dans la réinjection de l'écho
    double m_dcEntreeG, m_dcEntreeD, m_dcSortieG, m_dcSortieD; ///< filtre anti-continu
    qint64 m_horloge;                   ///< nombre total de trames calculées
    qint64 m_dernierPas;                ///< horloge du dernier effet PAS
    std::mt19937 m_alea;                ///< générateur pseudo-aléatoire
};

#endif // SON_H
