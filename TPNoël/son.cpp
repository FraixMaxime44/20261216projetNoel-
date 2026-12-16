/**
 * \file son.cpp
 * \brief Implémentation du synthétiseur procédural (voir son.h pour le principe).
 */
#include "son.h"

#include <QThread>
#include <QIODevice>
#include <QAudioOutput>
#include <QAudioFormat>
#include <QAudioDeviceInfo>
#include <QMutexLocker>
#include <cmath>
#include <algorithm>

namespace {
const int FE = 44100;                 ///< fréquence d'échantillonnage (Hz)
const double PI = 3.14159265358979323846;
const double CROCHE = 0.2;            ///< durée d'une croche au niveau 1 (s) : noire = 150
const int TAILLE_ECHO = FE;           ///< 1 s de mémoire pour l'écho
const int RETARD_G = static_cast<int>(0.30 * FE);
const int RETARD_D = static_cast<int>(0.45 * FE);

/** \brief Correction PolyBLEP : adoucit les fronts de l'onde carrée (moins de crénelage). */
double polyBlep(double t, double dt)
{
    if (t < dt) { t /= dt; return t + t - t * t - 1.0; }
    if (t > 1.0 - dt) { t = (t - 1.0) / dt; return t * t + t + t + 1.0; }
    return 0.0;
}
}

/**
 * \brief Périphérique virtuel lu par QAudioOutput (mode « pull ») :
 * chaque lecture demande au synthétiseur de calculer de nouveaux échantillons.
 */
class FluxAudio : public QIODevice
{
public:
    explicit FluxAudio(Son *son) : m_son(son) {}
    bool isSequential() const override { return true; }
    qint64 bytesAvailable() const override { return 16384 + QIODevice::bytesAvailable(); }
protected:
    qint64 readData(char *donnees, qint64 taille) override
    {
        int trames = static_cast<int>(taille / 4);
        if (trames > 8192) trames = 8192;
        if (trames <= 0) return 0;
        m_son->generer(reinterpret_cast<qint16 *>(donnees), trames);
        return static_cast<qint64>(trames) * 4;
    }
    qint64 writeData(const char *, qint64) override { return -1; }
private:
    Son *m_son; ///< synthétiseur qui fabrique le son
};

// ---------------------------------------------------------------------------
// Construction / destruction
// ---------------------------------------------------------------------------

Son::Son(QObject *parent)
    : QObject(parent), m_fil(nullptr), m_contexte(nullptr), m_flux(nullptr), m_sortie(nullptr),
      m_pas(0), m_compteurPas(0.0), m_facteurTempo(1.0),
      m_musiqueActive(true), m_musiqueSuspendue(false), m_enPause(false), m_muet(false),
      m_gainMusique(0.0), m_gainMaitre(1.0), m_coefFiltre(1.0), m_filtreG(0.0), m_filtreD(0.0),
      m_echoG(TAILLE_ECHO, 0.0f), m_echoD(TAILLE_ECHO, 0.0f), m_posEcho(0),
      m_amortiG(0.0), m_amortiD(0.0),
      m_dcEntreeG(0.0), m_dcEntreeD(0.0), m_dcSortieG(0.0), m_dcSortieD(0.0),
      m_horloge(0), m_dernierPas(-FE), m_alea(20141225u)
{
    m_voixEffets.reserve(32);
    composerMusique();
}

Son::~Son()
{
    if (m_fil) {
        m_fil->quit();   // le signal finished() détruit la sortie dans le thread audio
        m_fil->wait();
        delete m_fil;
    }
    delete m_flux;
    delete m_contexte;
}

void Son::demarrer()
{
    if (m_fil) return; // déjà démarré

    QAudioFormat format;
    format.setSampleRate(FE);
    format.setChannelCount(2);
    format.setSampleSize(16);
    format.setCodec("audio/pcm");
    format.setByteOrder(QAudioFormat::LittleEndian);
    format.setSampleType(QAudioFormat::SignedInt);

    QAudioDeviceInfo peripherique = QAudioDeviceInfo::defaultOutputDevice();
    if (peripherique.isNull() || !peripherique.isFormatSupported(format))
        return; // pas de carte son : tout devient silencieux, sans erreur

    m_fil = new QThread;
    m_contexte = new QObject;
    m_flux = new FluxAudio(this);
    m_contexte->moveToThread(m_fil);
    m_flux->moveToThread(m_fil);

    // Au démarrage du thread : création de la sortie audio DANS ce thread.
    connect(m_fil, &QThread::started, m_contexte, [this, format, peripherique]() {
        m_sortie = new QAudioOutput(peripherique, format);
        m_sortie->setBufferSize(FE * 4 * 60 / 1000); // ~60 ms de tampon
        m_flux->open(QIODevice::ReadOnly);
        m_sortie->start(m_flux);
    });
    // À l'arrêt du thread (toujours dans ce thread) : destruction propre.
    connect(m_fil, &QThread::finished, m_contexte, [this]() {
        if (m_sortie) {
            m_sortie->stop();
            delete m_sortie;
            m_sortie = nullptr;
        }
        m_flux->close();
    }, Qt::DirectConnection);

    {
        QMutexLocker verrou(&m_mutex);
        relancerMusiqueSansVerrou();
    }
    m_fil->start(QThread::HighPriority);
}

// ---------------------------------------------------------------------------
// Réglages publics (thread principal)
// ---------------------------------------------------------------------------

void Son::setMusiqueActive(bool actif)
{
    QMutexLocker verrou(&m_mutex);
    m_musiqueActive = actif;
}

void Son::setEnPause(bool pause)
{
    QMutexLocker verrou(&m_mutex);
    m_enPause = pause;
    if (!pause && m_musiqueSuspendue)
        relancerMusiqueSansVerrou();
}

void Son::setMuet(bool muet)
{
    QMutexLocker verrou(&m_mutex);
    m_muet = muet;
}

bool Son::estMuet() const
{
    QMutexLocker verrou(&m_mutex);
    return m_muet;
}

void Son::setIntensite(int niveau)
{
    QMutexLocker verrou(&m_mutex);
    if (niveau < 1) niveau = 1;
    m_facteurTempo = std::min(1.5, 1.0 + 0.05 * (niveau - 1));
}

void Son::relancerMusique()
{
    QMutexLocker verrou(&m_mutex);
    relancerMusiqueSansVerrou();
}

void Son::relancerMusiqueSansVerrou()
{
    m_musiqueSuspendue = false;
    m_pas = 0;
    m_compteurPas = 0.0;
    for (int i = 0; i < 4; ++i)
        m_voixMusique[i].active = false;
}

// ---------------------------------------------------------------------------
// Outils
// ---------------------------------------------------------------------------

double Son::frequenceMidi(double note)
{
    return 440.0 * std::pow(2.0, (note - 69.0) / 12.0); // la4 = note 69 = 440 Hz
}

double Son::hasard(double min, double max)
{
    std::uniform_real_distribution<double> loi(min, max);
    return loi(m_alea);
}

// ---------------------------------------------------------------------------
// Partition
// ---------------------------------------------------------------------------

/**
 * \brief Ajoute une mesure à la partition. Codage d'une case (une croche) :
 * note MIDI > 0 = nouvelle note, 0 = on prolonge, -1 = on relâche la note.
 * Pour la percussion : 1 = charleston, 2 = grosse caisse, 3 = caisse claire.
 */
void Son::ajouterMesure(std::vector<int> p1, std::vector<int> p2, std::vector<int> basse, std::vector<int> perc)
{
    std::vector<int> *canaux[4] = { &p1, &p2, &basse, &perc };
    size_t longueur = 0;
    for (int i = 0; i < 4; ++i)
        longueur = std::max(longueur, canaux[i]->size());
    for (int i = 0; i < 4; ++i) {
        canaux[i]->resize(longueur, 0);
        m_pistes[i].insert(m_pistes[i].end(), canaux[i]->begin(), canaux[i]->end());
    }
}

void Son::composerMusique()
{
    // Notes MIDI utiles (sol mineur)
    const int SOL2 = 43, FA2 = 41, MIb2 = 39, RE2 = 38, DO3 = 48, SIb2 = 46;
    const int FA4 = 65, SOL4 = 67, LA4 = 69, SIb4 = 70, DO5 = 72, RE5 = 74, MIb5 = 75, FA5 = 77, SOL5 = 79;
    const int FAd5 = 78, LA5 = 81, SIb5 = 82, DO6 = 84, RE6 = 86;
    const int basses[4] = { SOL2, FA2, MIb2, RE2 }; // basse descendante typique du chant

    // Ostinato de « Carol of the Bells » (mesure à 3/4 = 6 croches) : sib-la-sib-sol
    const std::vector<int> ostinato = { SIb4, 0, LA4, SIb4, SOL4, 0 };
    const std::vector<int> tierces  = { RE5, 0, DO5, RE5, SIb4, 0 };
    const std::vector<int> sixtes   = { SOL5, 0, FA5, SOL5, MIb5, 0 };
    const std::vector<int> silence  = { -1, 0, 0, 0, 0, 0 };
    const std::vector<int> percDouce = { 2, 0, 0, 1, 0, 0 };
    const std::vector<int> percPleine = { 2, 0, 1, 1, 3, 0 };

    // Mesures 1-4 : l'ostinato seul, dans la pénombre
    for (int m = 0; m < 4; ++m)
        ajouterMesure(ostinato, silence, { SOL2, 0, 0, 0, 0, 0 }, percDouce);
    // Mesures 5-8 : deuxième voix en tierces, basse qui descend
    for (int m = 0; m < 4; ++m)
        ajouterMesure(ostinato, tierces, { basses[m], 0, 0, 0, 0, 0 }, percDouce);
    // Mesures 9-12 : voix aiguë en sixtes
    for (int m = 0; m < 4; ++m)
        ajouterMesure(ostinato, sixtes, { basses[m], 0, 0, 0, 0, 0 }, percPleine);
    // Mesures 13-16 : la phrase « merry, merry, merry Christmas » qui descend
    const std::vector<int> phrase[4] = {
        { RE5, RE5, RE5, DO5, SIb4, 0 }, { DO5, DO5, DO5, SIb4, LA4, 0 },
        { SIb4, SIb4, SIb4, LA4, SOL4, 0 }, { FA4, SOL4, LA4, SOL4, -1, 0 } };
    for (int m = 0; m < 4; ++m)
        ajouterMesure(ostinato, phrase[m], { basses[m], 0, 0, DO3, 0, 0 }, percPleine);
    // Mesures 17-24 : cloches lointaines dans l'aigu (l'écho les prolonge)
    const std::vector<int> cloches[4] = {
        { RE6, 0, 0, SIb5, 0, 0 }, { DO6, 0, 0, LA5, 0, 0 },
        { SIb5, 0, 0, SOL5, 0, 0 }, { LA5, 0, 0, FAd5, 0, 0 } };
    for (int m = 0; m < 8; ++m)
        ajouterMesure(ostinato, cloches[m % 4], { basses[m % 4], 0, 0, basses[m % 4] + 7, 0, 0 }, percPleine);
    // Mesures 25-32 : retour au thème en tierces, puis on s'efface
    for (int m = 0; m < 8; ++m)
        ajouterMesure(ostinato, m < 4 ? tierces : silence, { basses[m % 4], 0, 0, 0, 0, 0 },
                      m < 6 ? percDouce : std::vector<int>{ 2, 0, 0, 0, 0, 0 });

    // « God Rest Ye Merry Gentlemen » (4/4 = 8 croches), deux fois la première phrase :
    // sol sol ré ré | do sib la sol | fa sol la sib | do ré—
    const std::vector<int> grA = { SOL4, 0, SOL4, 0, RE5, 0, RE5, 0 };
    const std::vector<int> grB = { DO5, 0, SIb4, 0, LA4, 0, SOL4, 0 };
    const std::vector<int> grC = { FA4, 0, SOL4, 0, LA4, 0, SIb4, 0 };
    const std::vector<int> grD = { DO5, 0, RE5, 0, 0, 0, -1, 0 };
    const std::vector<int> grD2 = { DO5, 0, SIb4, 0, LA4, 0, SOL4, -1 };
    const std::vector<int> percGR = { 2, 0, 1, 0, 3, 0, 1, 0 };
    ajouterMesure(grA, { SIb4, 0, 0, 0, 0, 0, 0, 0 }, { SOL2, 0, 0, 0, RE2, 0, 0, 0 }, percGR);
    ajouterMesure(grB, { MIb5 - 12, 0, 0, 0, RE5 - 12, 0, 0, 0 }, { MIb2, 0, 0, 0, RE2, 0, 0, 0 }, percGR);
    ajouterMesure(grC, { DO5 - 12, 0, 0, 0, RE5 - 12, 0, 0, 0 }, { FA2, 0, 0, 0, SIb2, 0, 0, 0 }, percGR);
    ajouterMesure(grD, { MIb5 - 12, 0, 0, 0, FAd5 - 12, 0, -1, 0 }, { DO3, 0, 0, 0, RE2, 0, 0, 0 }, percGR);
    ajouterMesure(grA, { SIb4, 0, 0, 0, 0, 0, 0, 0 }, { SOL2, 0, 0, 0, RE2, 0, 0, 0 }, percGR);
    ajouterMesure(grB, { MIb5 - 12, 0, 0, 0, RE5 - 12, 0, 0, 0 }, { MIb2, 0, 0, 0, RE2, 0, 0, 0 }, percGR);
    ajouterMesure(grC, { DO5 - 12, 0, 0, 0, RE5 - 12, 0, 0, 0 }, { FA2, 0, 0, 0, SIb2, 0, 0, 0 }, percGR);
    ajouterMesure(grD2, { FAd5 - 12, 0, 0, 0, 0, 0, -1, 0 }, { RE2, 0, 0, 0, SOL2, 0, 0, 0 }, { 2, 0, 0, 0, 2, 0, 0, 0 });
}

// ---------------------------------------------------------------------------
// Séquenceur
// ---------------------------------------------------------------------------

void Son::declencherNoteMusique(int canal, int note)
{
    Voix v;
    v.active = true;
    v.freq = frequenceMidi(note);
    v.phase = m_voixMusique[canal].phase; // continuité de phase : pas de « clic »
    switch (canal) {
    case 0: // mélodie principale : carré 25 %, son de cloche qui s'éteint
        v.forme = CARRE; v.rapport = 0.25; v.volume = 0.20; v.pan = -0.25;
        v.attaque = 0.004; v.declin = 0.35; v.maintien = 0.25; v.relache = 0.15;
        break;
    case 1: // deuxième voix : carré 12,5 %, plus fin et plus doux
        v.forme = CARRE; v.rapport = 0.125; v.volume = 0.13; v.pan = 0.3;
        v.attaque = 0.01; v.declin = 0.5; v.maintien = 0.3; v.relache = 0.3; v.vibrato = 0.08;
        break;
    default: // basse : triangle
        v.forme = TRIANGLE; v.volume = 0.32; v.pan = 0.0;
        v.attaque = 0.006; v.declin = 0.6; v.maintien = 0.6; v.relache = 0.12;
        break;
    }
    m_voixMusique[canal] = v;
}

void Son::declencherPercussion(int type)
{
    Voix v;
    v.active = true;
    v.forme = BRUIT;
    v.attaque = 0.001; v.maintien = 0.0; v.relache = 0.01;
    if (type == 1) {        // charleston : bruit aigu très court
        v.freq = 14000; v.volume = 0.045; v.declin = 0.035; v.pan = 0.2;
    } else if (type == 2) { // grosse caisse sourde : bruit grave qui descend
        v.freq = 900; v.volume = 0.16; v.declin = 0.14; v.multGlisse = std::pow(2.0, -4.0 / FE);
    } else {                // caisse claire « balai »
        v.freq = 5000; v.volume = 0.06; v.declin = 0.12; v.pan = -0.1;
    }
    m_voixMusique[3] = v;
}

void Son::avancerSequenceur()
{
    const int nb = static_cast<int>(m_pistes[0].size());
    if (nb == 0) return;
    for (int canal = 0; canal < 3; ++canal) {
        const int n = m_pistes[canal][m_pas];
        if (n > 0) {
            declencherNoteMusique(canal, n);
        } else if (n < 0 && m_voixMusique[canal].active && !m_voixMusique[canal].relachee) {
            m_voixMusique[canal].relachee = true;
            m_voixMusique[canal].niveauRelache = m_voixMusique[canal].niveau;
            m_voixMusique[canal].ageRelache = 0.0;
        }
    }
    if (m_pistes[3][m_pas] > 0)
        declencherPercussion(m_pistes[3][m_pas]);
    m_pas = (m_pas + 1) % nb;
}

// ---------------------------------------------------------------------------
// Oscillateurs + enveloppe
// ---------------------------------------------------------------------------

double Son::calculerVoix(Voix &v)
{
    if (!v.active) return 0.0;
    if (v.retard > 0) { --v.retard; return 0.0; }
    const double dt = 1.0 / FE;

    // 1) Enveloppe ADSR
    double env;
    if (!v.relachee) {
        if (v.age < v.attaque)
            env = v.age / v.attaque;
        else if (v.age < v.attaque + v.declin)
            env = 1.0 - (1.0 - v.maintien) * (v.age - v.attaque) / v.declin;
        else {
            env = v.maintien;
            if (env <= 0.0) { v.active = false; return 0.0; }
        }
        v.niveau = env;
        if (v.duree >= 0.0 && v.age >= v.duree) {
            v.relachee = true;
            v.niveauRelache = env;
            v.ageRelache = 0.0;
        }
    } else {
        env = v.niveauRelache * (1.0 - v.ageRelache / v.relache);
        v.ageRelache += dt;
        if (env <= 0.0) { v.active = false; return 0.0; }
    }
    v.age += dt;

    // 2) Fréquence (glissando + vibrato)
    double f = v.freq;
    if (v.vibrato > 0.0)
        f *= std::pow(2.0, v.vibrato * std::sin(2.0 * PI * 5.5 * v.age) / 12.0);
    v.freq *= v.multGlisse;
    if (v.freq < 20.0) v.freq = 20.0;
    if (v.freq > 20000.0) v.freq = 20000.0;
    const double increment = f / FE;

    // 3) Oscillateur
    double s = 0.0;
    if (v.forme == CARRE) {
        s = (v.phase < v.rapport ? 1.0 : -1.0)
            + polyBlep(v.phase, increment)
            - polyBlep(std::fmod(v.phase + 1.0 - v.rapport, 1.0), increment);
    } else if (v.forme == TRIANGLE) {
        const double tri = 4.0 * std::fabs(v.phase - 0.5) - 1.0;   // -1..1
        s = std::floor((tri + 1.0) * 7.5 + 0.5) / 7.5 - 1.0;        // 16 marches, comme la NES
    } else {
        v.compteurBruit += f / FE;
        while (v.compteurBruit >= 1.0) { // registre à décalage 15 bits de la NES
            const quint16 bit = static_cast<quint16>((v.lfsr ^ (v.lfsr >> 1)) & 1u);
            v.lfsr = static_cast<quint16>((v.lfsr >> 1) | (bit << 14));
            v.compteurBruit -= 1.0;
        }
        s = (v.lfsr & 1u) ? 1.0 : -1.0;
    }
    v.phase += increment;
    if (v.phase >= 1.0) v.phase -= std::floor(v.phase);
    return s * env * v.volume;
}

// ---------------------------------------------------------------------------
// Effets sonores
// ---------------------------------------------------------------------------

void Son::ajouterNoteEffet(int forme, double freq, double debut, double duree, double volume,
                           double rapport, double pan, double glisse, double vibrato)
{
    Voix v;
    v.active = true;
    v.forme = forme;
    v.freq = freq;
    v.rapport = rapport;
    v.volume = volume;
    v.pan = pan;
    v.multGlisse = std::pow(2.0, glisse / FE); // glisse en octaves par seconde
    v.vibrato = vibrato;
    v.attaque = 0.002;
    v.declin = duree;
    v.maintien = 0.35;
    v.relache = 0.06;
    v.duree = duree;
    v.retard = static_cast<int>(debut * FE);
    v.lfsr = static_cast<quint16>(1 + (m_alea() & 0x3FFF));

    for (size_t i = 0; i < m_voixEffets.size(); ++i) {
        if (!m_voixEffets[i].active) { m_voixEffets[i] = v; return; }
    }
    if (m_voixEffets.size() < 32) m_voixEffets.push_back(v);
    else m_voixEffets[static_cast<size_t>(m_alea() % 32u)] = v; // plus de place : on remplace
}

void Son::jouer(Effet effet)
{
    QMutexLocker verrou(&m_mutex);
    switch (effet) {
    case PAS: {
        // Crissement de neige : très court, discret, varié, limité à ~14 par seconde
        if (m_horloge - m_dernierPas < FE * 7 / 100) return;
        m_dernierPas = m_horloge;
        ajouterNoteEffet(BRUIT, hasard(5000, 9000), 0.0, 0.025, 0.035, 0.5, hasard(-0.3, 0.3), -2.0);
        break;
    }
    case RAMASSAGE: { // arpège scintillant en majeur, vers l'aigu
        const int notes[5] = { 79, 83, 86, 91, 95 };
        for (int i = 0; i < 5; ++i) {
            ajouterNoteEffet(CARRE, frequenceMidi(notes[i]), i * 0.04, 0.06, 0.12, 0.25, -0.2 + 0.1 * i);
            ajouterNoteEffet(CARRE, frequenceMidi(notes[i] + 12), i * 0.04 + 0.02, 0.05, 0.04, 0.125, 0.3);
        }
        break;
    }
    case HOTTE_PLEINE: // « refusé » : deux bourdonnements graves dissonants
        for (int i = 0; i < 2; ++i) {
            ajouterNoteEffet(CARRE, 110.0, i * 0.12, 0.08, 0.14, 0.5, -0.1);
            ajouterNoteEffet(CARRE, 116.5, i * 0.12, 0.08, 0.12, 0.25, 0.1);
        }
        break;
    case DEPOT: // pièce : si5 puis mi6, deux fois en écho
        ajouterNoteEffet(CARRE, frequenceMidi(83), 0.0, 0.07, 0.14, 0.5);
        ajouterNoteEffet(CARRE, frequenceMidi(88), 0.07, 0.28, 0.14, 0.5);
        ajouterNoteEffet(CARRE, frequenceMidi(83), 0.20, 0.05, 0.05, 0.25, 0.5);
        ajouterNoteEffet(CARRE, frequenceMidi(88), 0.25, 0.20, 0.05, 0.25, 0.5);
        break;
    case CONTACT: // choc : bruit + chute de hauteur
        ajouterNoteEffet(BRUIT, 4000, 0.0, 0.28, 0.28, 0.5, 0.0, -3.0);
        ajouterNoteEffet(CARRE, 420, 0.0, 0.25, 0.18, 0.5, 0.0, -4.0);
        ajouterNoteEffet(CARRE, 445, 0.0, 0.25, 0.10, 0.125, 0.0, -4.0);
        break;
    case VICTOIRE: { // « Jingle Bells » : mi mi mi— mi mi mi— mi sol do ré mi———
        m_musiqueSuspendue = true;
        const double c = 0.12; // une croche
        const double mel[11][3] = { {0,1,76},{1,1,76},{2,2,76},{4,1,76},{5,1,76},{6,2,76},
                                    {8,1,76},{9,1,79},{10,1.5,72},{11.5,0.5,74},{12,4,76} };
        for (int i = 0; i < 11; ++i)
            ajouterNoteEffet(CARRE, frequenceMidi(mel[i][2]), mel[i][0] * c, mel[i][1] * c * 0.85, 0.15, 0.5, -0.15);
        const double basse[7][2] = { {0,48},{2,55},{4,48},{6,55},{8,48},{10,43},{12,48} };
        for (int i = 0; i < 7; ++i)
            ajouterNoteEffet(TRIANGLE, frequenceMidi(basse[i][1]), basse[i][0] * c, (i == 6 ? 4 : 1.6) * c, 0.3);
        ajouterNoteEffet(CARRE, frequenceMidi(79), 12 * c, 4 * c, 0.08, 0.25, 0.3, 0.0, 0.15);
        ajouterNoteEffet(CARRE, frequenceMidi(84), 12 * c, 4 * c, 0.07, 0.125, 0.4, 0.0, 0.15);
        ajouterNoteEffet(BRUIT, 15000, 12 * c, 0.3, 0.05, 0.5, 0.0);
        break;
    }
    case DEFAITE: { // descente chromatique triste, dernière note qui tremble et tombe
        m_musiqueSuspendue = true;
        const int notes[4] = { 67, 66, 65, 64 };
        for (int i = 0; i < 4; ++i)
            ajouterNoteEffet(CARRE, frequenceMidi(notes[i]), i * 0.3, i == 3 ? 1.0 : 0.26, 0.16, 0.5, 0.0,
                             i == 3 ? -0.4 : 0.0, i == 3 ? 0.35 : 0.0);
        ajouterNoteEffet(TRIANGLE, frequenceMidi(43), 0.0, 0.85, 0.3);
        ajouterNoteEffet(TRIANGLE, frequenceMidi(40), 0.9, 1.0, 0.3, 0.5, 0.0, -0.3);
        break;
    }
    case PAUSE:
        ajouterNoteEffet(CARRE, 880, 0.0, 0.04, 0.10, 0.5);
        ajouterNoteEffet(CARRE, 660, 0.05, 0.05, 0.10, 0.5);
        break;
    case REPRISE:
        ajouterNoteEffet(CARRE, 660, 0.0, 0.04, 0.10, 0.5);
        ajouterNoteEffet(CARRE, 990, 0.05, 0.05, 0.10, 0.5);
        break;
    case NIVEAU_SUIVANT: // balayage montant + scintillement
        ajouterNoteEffet(CARRE, 300, 0.0, 0.5, 0.13, 0.25, -0.2, 3.0);
        ajouterNoteEffet(CARRE, 450, 0.05, 0.45, 0.07, 0.125, 0.3, 3.0);
        ajouterNoteEffet(BRUIT, 9000, 0.3, 0.3, 0.04, 0.5, 0.0, 1.0);
        relancerMusiqueSansVerrou();
        break;
    }
}

// ---------------------------------------------------------------------------
// Mixage : séquenceur + voix + filtre + écho + limiteur
// ---------------------------------------------------------------------------

void Son::generer(qint16 *tampon, int nbTrames)
{
    QMutexLocker verrou(&m_mutex);
    const double lissage = 1.0 / (0.05 * FE); // transitions de volume en ~50 ms
    const double cibleMusique = (m_musiqueActive && !m_musiqueSuspendue) ? (m_enPause ? 0.3 : 1.0) : 0.0;
    const double cibleFiltre = m_enPause ? 0.05 : 1.0; // ~350 Hz de coupure en pause
    const double cibleMaitre = m_muet ? 0.0 : 1.0;
    const bool sequenceurEnMarche = cibleMusique > 0.0;

    for (int i = 0; i < nbTrames; ++i) {
        // 1) Séquenceur : une case de partition par croche
        if (sequenceurEnMarche) {
            m_compteurPas -= 1.0;
            if (m_compteurPas <= 0.0) {
                avancerSequenceur();
                m_compteurPas += CROCHE / m_facteurTempo * FE;
            }
        }

        // 2) Musique
        double musG = 0.0, musD = 0.0;
        for (int c = 0; c < 4; ++c) {
            Voix &v = m_voixMusique[c];
            const double s = calculerVoix(v);
            musG += s * std::sqrt(0.5 * (1.0 - v.pan));
            musD += s * std::sqrt(0.5 * (1.0 + v.pan));
        }
        m_coefFiltre += (cibleFiltre - m_coefFiltre) * lissage;
        m_filtreG += m_coefFiltre * (musG - m_filtreG);
        m_filtreD += m_coefFiltre * (musD - m_filtreD);
        m_gainMusique += (cibleMusique - m_gainMusique) * lissage;
        musG = m_filtreG * m_gainMusique;
        musD = m_filtreD * m_gainMusique;

        // 3) Effets
        double effG = 0.0, effD = 0.0;
        for (size_t e = 0; e < m_voixEffets.size(); ++e) {
            Voix &v = m_voixEffets[e];
            if (!v.active) continue;
            const double s = calculerVoix(v);
            effG += s * std::sqrt(0.5 * (1.0 - v.pan));
            effD += s * std::sqrt(0.5 * (1.0 + v.pan));
        }

        // 4) Écho « ping-pong » avec réinjection assombrie
        const int lectureG = (m_posEcho - RETARD_G + TAILLE_ECHO) % TAILLE_ECHO;
        const int lectureD = (m_posEcho - RETARD_D + TAILLE_ECHO) % TAILLE_ECHO;
        const double retourG = m_echoG[lectureG];
        const double retourD = m_echoD[lectureD];
        m_amortiG += 0.3 * (retourD - m_amortiG);
        m_amortiD += 0.3 * (retourG - m_amortiD);
        m_echoG[m_posEcho] = static_cast<float>(0.35 * musG + 0.12 * effG + 0.38 * m_amortiG);
        m_echoD[m_posEcho] = static_cast<float>(0.35 * musD + 0.12 * effD + 0.38 * m_amortiD);
        m_posEcho = (m_posEcho + 1) % TAILLE_ECHO;

        double g = musG + effG + 0.5 * retourG;
        double d = musD + effD + 0.5 * retourD;

        // 5) Filtre anti-composante continue, volume général, limiteur doux
        const double sortieG = g - m_dcEntreeG + 0.995 * m_dcSortieG;
        const double sortieD = d - m_dcEntreeD + 0.995 * m_dcSortieD;
        m_dcEntreeG = g; m_dcEntreeD = d;
        m_dcSortieG = sortieG; m_dcSortieD = sortieD;
        m_gainMaitre += (cibleMaitre - m_gainMaitre) * lissage;
        g = std::tanh(sortieG * 1.1) * m_gainMaitre;
        d = std::tanh(sortieD * 1.1) * m_gainMaitre;

        tampon[2 * i]     = static_cast<qint16>(g * 31000.0);
        tampon[2 * i + 1] = static_cast<qint16>(d * 31000.0);
        ++m_horloge;
    }
}
