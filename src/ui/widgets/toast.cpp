// ----------------------------------------------------------------------------
// toast.cpp
// Rôle    : le widget d'une notification et la pile qui les empile (N-6, sprint 07).
// Module  : M8-U   Exigences : N-6 · criteres de sortie du sprint 07
// Auteur  : Stane            Date : 12/12/2026
// Remarque: aucune couleur n'est ecrite ici : les quatre variantes sont des proprietes lues
//           par la feuille globale (theme.cpp), comme soldePositif sur la page Comptes.
//           La durée par défaut dépend du type ; les durées explicites restent respectées.
// ----------------------------------------------------------------------------
#include "ui/widgets/toast.h"

#include <QEvent>
#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "ui/icones.h"
#include "ui/jetons.h"
#include "ui/theme.h"

namespace
{
// Le fondu : plein au depart, transparent a la fin. Nommes plutot qu'ecrits dans le code,
// parce qu'ils decrivent une intention (« visible » / « efface ») et non une mesure.
const qreal OPACITE_VISIBLE = 1.0;
const qreal OPACITE_EFFACEE = 0.0;

// Le garde-fou de fin de vie : si l'animation ne peut pas se terminer (aucune boucle
// d'evenements), on ferme quand meme le toast un peu apres la duree du fondu. Sans lui, un
// toast fantome resterait a l'ecran pour toujours.
const int GARDE_FIN_MS = 120;

// La largeur plancher d'un toast : en dessous, le texte se replie trop et le toast devient
// plus haut que large.
const int LARGEUR_MIN = 200;
}   // namespace

// ------------------------------------------------------------------------- Toast

Toast::Toast(QWidget *parent)
    : QFrame(parent)
{
    construire_interface();

    m_opacite = new QGraphicsOpacityEffect(this);
    m_opacite->setOpacity(OPACITE_VISIBLE);
    setGraphicsEffect(m_opacite);

    m_animation = new QPropertyAnimation(m_opacite, "opacity", this);
    m_animation->setDuration(Jetons::Mouvement::normal);
    connect(m_animation, &QPropertyAnimation::finished, this, [this]() {
        if (m_est_termine) {
            terminer();
        }
    });

    m_minuteur = new QTimer(this);
    m_minuteur->setSingleShot(true);
    m_minuteur->setTimerType(Qt::PreciseTimer);
    connect(m_minuteur, &QTimer::timeout, this, &Toast::expirer);
}

void Toast::construire_interface()
{
    // Sans WA_StyledBackground, un QFrame ne peint pas le fond de sa feuille : le toast
    // serait transparent (meme piege que la carte EtatVide, mesure du 03/12).
    setObjectName(QStringLiteral("toast"));
    setAttribute(Qt::WA_StyledBackground, true);

    // Le toast n'interrompt pas une saisie. Le bouton Fermer reste accessible par Tab.
    setFocusPolicy(Qt::NoFocus);

    auto *disposition = new QHBoxLayout(this);
    disposition->setContentsMargins(Jetons::Espace::m, Jetons::Espace::s, Jetons::Espace::m,
                                    Jetons::Espace::s);
    disposition->setSpacing(Jetons::Espace::s);

    ajouter_le_contenu(disposition);

    m_action = new QPushButton(this);
    m_action->setObjectName(QStringLiteral("toastAction"));
    m_action->setFocusPolicy(Qt::NoFocus);
    m_action->setCursor(Qt::PointingHandCursor);
    m_action->setFlat(true);
    m_action->setVisible(false);
    connect(m_action, &QPushButton::clicked, this, [this]() {
        // Le QTimer peut etre retarde par une boucle d'evenements occupee : refuser
        // aussi tout clic recu apres la duree reelle, meme si le fondu n'a pas commence.
        if (m_horloge_action.isValid() && m_horloge_action.elapsed() >= m_delai_action) {
            expirer();
            return;
        }
        emit action_demandee();   // l'appelant annule ce qu'il a fait
        expirer();                // et le toast a fini son travail
    });
    disposition->addWidget(m_action, 0, Qt::AlignVCenter);
    m_fermer = new QPushButton(QString::fromUtf8("×"), this);
    m_fermer->setObjectName(QStringLiteral("toastFermer"));
    m_fermer->setAccessibleName(tr("Fermer la notification"));
    m_fermer->setToolTip(tr("Fermer la notification"));
    m_fermer->setFocusPolicy(Qt::StrongFocus);
    m_fermer->setFlat(true);
    m_fermer->installEventFilter(this);
    connect(m_fermer, &QPushButton::clicked, this, &Toast::expirer);
    disposition->addWidget(m_fermer, 0, Qt::AlignTop);
}

void Toast::ajouter_le_contenu(QHBoxLayout *disposition)
{
    m_icone = new QLabel(this);
    m_icone->setObjectName(QStringLiteral("toastIcone"));
    m_icone->setFocusPolicy(Qt::NoFocus);
    disposition->addWidget(m_icone, 0, Qt::AlignTop);

    auto *textes = new QVBoxLayout;
    textes->setContentsMargins(0, 0, 0, 0);
    textes->setSpacing(0);

    m_mot = new QLabel(this);
    m_mot->setObjectName(QStringLiteral("toastMot"));
    m_mot->setFocusPolicy(Qt::NoFocus);

    m_texte = new QLabel(this);
    m_texte->setObjectName(QStringLiteral("toastTexte"));
    m_texte->setFocusPolicy(Qt::NoFocus);
    m_texte->setWordWrap(true);
    m_texte->setTextFormat(Qt::PlainText);

    textes->addWidget(m_mot);
    textes->addWidget(m_texte);
    disposition->addLayout(textes, 1);
}

QString Toast::texte() const
{
    return m_texte->text();
}

QString Toast::mot() const
{
    return m_mot->text();
}

bool Toast::a_action() const
{
    return m_action->isVisible() && !m_action->text().isEmpty();
}

void Toast::applique_style(Type type)
{
    // Une variante = un mot, une propriete de style, une icone et sa teinte. Le MOT est
    // aussi important que la couleur : « Enregistre », « Attention », « Erreur » se lisent
    // sans distinguer le vert du rouge.
    QString mot;
    QString variante;
    Icones::Nom icone = Icones::Nom::Succes;
    QColor teinte(Theme::positif());

    switch (type) {
    case Type::succes:
        mot = tr("Enregistré");
        variante = QStringLiteral("toastSucces");
        icone = Icones::Nom::Succes;
        teinte = QColor(Theme::positif());
        break;
    case Type::info:
        mot = tr("Information");
        variante = QStringLiteral("toastInfo");
        icone = Icones::Nom::Info;
        teinte = QColor(Theme::accent());
        break;
    case Type::avertissement:
        mot = tr("Attention");
        variante = QStringLiteral("toastAvertissement");
        icone = Icones::Nom::Attention;
        teinte = QColor(Theme::avertissement());
        break;
    case Type::erreur:
        mot = tr("Erreur");
        variante = QStringLiteral("toastErreur");
        icone = Icones::Nom::Erreur;
        teinte = QColor(Theme::negatif());
        break;
    }

    m_mot->setText(mot);
    m_icone->setPixmap(Icones::pixmap(icone, Jetons::Icone::petite, teinte));
    Theme::appliquer_variante(this, variante);
}

int Toast::duree_par_type(Type type)
{
    switch (type) {
    case Type::avertissement: return 7000;
    case Type::erreur: return 8000;
    default: return 5000;
    }
}
void Toast::actualiser_pause()
{
    if (m_est_termine) { return; }
    // Une action reversible garde sa duree reelle : jamais de pause d'undo.
    if (m_action->text().isEmpty() && (m_survol || m_focus_fermer)) {
        if (m_minuteur->isActive()) {
            m_restant_ms = qMax(0, m_minuteur->remainingTime());
            m_minuteur->stop();
        }
    } else if (!m_minuteur->isActive()) {
        m_minuteur->start(qMax(1, m_restant_ms));
    }
}
void Toast::enterEvent(QEvent *evenement)
{
    m_survol = true; actualiser_pause(); QFrame::enterEvent(evenement);
}
void Toast::leaveEvent(QEvent *evenement)
{
    m_survol = false; actualiser_pause(); QFrame::leaveEvent(evenement);
}
bool Toast::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet == m_fermer && (evenement->type() == QEvent::FocusIn || evenement->type() == QEvent::FocusOut)) {
        m_focus_fermer = evenement->type() == QEvent::FocusIn; actualiser_pause();
    }
    return QFrame::eventFilter(objet, evenement);
}
void Toast::afficher(const QString &texte, Type type, const QString &action, int duree_en_ms)
{
    ++m_generation;
    m_animation->stop();
    m_type = type;
    m_est_termine = false;
    m_a_signale = false;

    m_texte->setText(texte);
    m_action->setEnabled(true);
    m_fermer->setEnabled(true);
    m_action->setText(action);
    m_action->setVisible(!action.isEmpty());
    applique_style(type);

    m_opacite->setOpacity(OPACITE_VISIBLE);
    setVisible(true);
    adjustSize();

    // Le rafraichissement d'un toast identique repart pour une duree pleine : la minuterie
    // est relancee, jamais cumulee.
    m_minuteur->stop();
    m_restant_ms = duree_en_ms > 0 ? duree_en_ms : DUREE_STANDARD;
    m_delai_action = m_restant_ms;
    m_horloge_action.start();
    actualiser_pause();
}

int Toast::temps_restant() const
{
    if (m_est_termine) { return 0; }
    return m_minuteur->isActive() ? qMax(0, m_minuteur->remainingTime()) : m_restant_ms;
}

void Toast::expirer()
{
    if (m_est_termine) {
        return;
    }
    m_est_termine = true;
    m_minuteur->stop();
    m_action->setEnabled(false);
    m_fermer->setEnabled(false);

    // Fondu de sortie (180 ms, jeton « normal »), puis le garde-fou.
    m_animation->stop();
    m_animation->setStartValue(m_opacite->opacity());
    m_animation->setEndValue(OPACITE_EFFACEE);
    m_animation->setDuration(Jetons::Mouvement::normal);
    m_animation->start();
    const unsigned int generation = m_generation;
    QTimer::singleShot(Jetons::Mouvement::normal + GARDE_FIN_MS, this, [this, generation]() {
        if (generation == m_generation && m_est_termine) { terminer(); }
    });
}

void Toast::terminer()
{
    if (m_a_signale) {
        return;   // termine() ne part qu'une fois, meme si le fondu et le garde-fou arrivent
    }
    m_a_signale = true;
    setVisible(false);
    emit termine(this);
}

// --------------------------------------------------------------------- PileToasts

PileToasts::PileToasts(QWidget *parent)
    : QWidget(parent)
{
    setObjectName(QStringLiteral("pileToasts"));
    setFocusPolicy(Qt::NoFocus);

    m_disposition = new QVBoxLayout(this);
    m_disposition->setContentsMargins(0, 0, 0, 0);
    m_disposition->setSpacing(Jetons::Espace::s);
    // L'elastique est EN HAUT : les toasts restent colles en bas, et le dernier arrive
    // pousse les autres vers le haut au lieu de flotter.
    m_disposition->addStretch(1);

    // La pile suit la taille de son parent sans qu'on ait a modifier FenetrePrincipale a
    // chaque nouveau redimensionnement possible.
    if (parent != nullptr) {
        parent->installEventFilter(this);
    }
    setVisible(false);
}

Toast *PileToasts::notifier(const QString &texte, Toast::Type type, const QString &action,
                            int duree_en_ms)
{
    // Un toast identique deja affiche est RAFRAICHI, pas duplique : deux fois « Opération
    // enregistrée » empiles ne disent rien de plus et masquent les autres alertes.
    for (Toast *visible : m_visibles) {
        if (visible->texte() == texte && visible->type() == type
            && visible->bouton_action()->text() == action) {
            visible->afficher(texte, type, action, duree_en_ms);
            return visible;
        }
    }

    Demande demande;
    demande.texte = texte;
    demande.type = type;
    demande.action = action;
    demande.duree = duree_en_ms;

    if (m_visibles.size() >= VISIBLES_MAX) {
        // Trois visibles au maximum : le quatrieme attend son tour (cas limite de la fiche).
        m_attente.append(demande);
        return nullptr;
    }
    return creer(demande);
}

Toast *PileToasts::notifier_prioritaire(const QString &texte, Toast::Type type,
                                         const QString &action, int duree_en_ms)
{
    // Un geste reversible doit etre visible immediatement. Les deux actions de la page
    // Transactions possedent chacune un message distinct ; les doublons sont rafraichis.
    for (Toast *visible : m_visibles) {
        if (visible->texte() == texte && visible->type() == type
            && visible->bouton_action()->text() == action) {
            visible->afficher(texte, type, action, duree_en_ms);
            return visible;
        }
    }
    if (m_visibles.size() >= VISIBLES_MAX) {
        Toast *victime = nullptr;
        for (Toast *visible : m_visibles) {
            if (visible->bouton_action()->text().isEmpty()) { victime = visible; break; }
        }
        if (!victime) {
            // Aucun toast informatif a suspendre : ne jamais creer une action factice en file.
            return nullptr;
        }
        const int restant = victime->temps_restant();
        if (restant > 0) {
            Demande report;
            report.texte = victime->texte(); report.type = victime->type();
            report.duree = restant;
            m_attente.prepend(report);
        }
        m_visibles.removeOne(victime);
        m_disposition->removeWidget(victime);
        victime->hide();
        victime->deleteLater();
    }
    Demande demande;
    demande.texte = texte; demande.type = type; demande.action = action;
    demande.duree = duree_en_ms;
    return creer(demande);
}

Toast *PileToasts::creer(const Demande &demande)
{
    auto *toast = new Toast(this);
    m_disposition->addWidget(toast);
    m_visibles.append(toast);
    connect(toast, &Toast::termine, this, &PileToasts::retirer);

    // La largeur est fixee ici : c'est elle qui donne une hauteur previsible au texte
    // replie, donc une pile de taille stable.
    QWidget *zone = parentWidget();
    const int marge = int(MARGE);
    const int largeur = (zone != nullptr) ? qMin(int(Toast::LARGEUR_MAX), zone->width() - 2 * marge)
                                          : int(Toast::LARGEUR_MAX);
    toast->setFixedWidth(qMax(LARGEUR_MIN, largeur));

    toast->afficher(demande.texte, demande.type, demande.action, demande.duree);
    setVisible(true);
    repositionner();
    return toast;
}

void PileToasts::retirer(Toast *toast)
{
    // Le toast s'est ferme (minuterie, clic, garde-fou) : on libere sa place et on donne la
    // parole a celui qui attendait, puis on replace la pile (elle a change de hauteur).
    if (!m_visibles.removeOne(toast)) {
        return;
    }
    m_disposition->removeWidget(toast);
    toast->deleteLater();

    promouvoir();
    repositionner();
    if (m_visibles.isEmpty() && m_attente.isEmpty()) {
        setVisible(false);
    }
}

void PileToasts::promouvoir()
{
    // Une place s'est liberee : on sert la file dans l'ordre d'arrivee, jamais par priorite.
    // Une alerte de budget n'a pas a doubler la confirmation d'un enregistrement.
    while (m_visibles.size() < VISIBLES_MAX && !m_attente.isEmpty()) {
        creer(m_attente.takeFirst());
    }
}

void PileToasts::vider()
{
    // Fermeture demandee par l'application (changement de page, reinitialisation) : on ne
    // laisse ni toast visible ni file d'attente derriere soi.
    m_attente.clear();
    const QList<Toast *> copie = m_visibles;
    m_visibles.clear();
    for (Toast *toast : copie) {
        m_disposition->removeWidget(toast);
        toast->setVisible(false);
        toast->deleteLater();
    }
    setVisible(false);
}

void PileToasts::repositionner()
{
    QWidget *zone = parentWidget();
    if (zone == nullptr || m_visibles.isEmpty()) {
        return;
    }

    // La pile se mesure sur son contenu, sans jamais depasser la zone disponible : a
    // 960 x 600, deux marges de 24 px et la largeur d'un toast tiennent encore.
    const QSize souhaitee = m_disposition->sizeHint();
    const int marge = int(MARGE);
    const int largeur_max = qMax(LARGEUR_MIN, zone->width() - 2 * marge);
    const int hauteur_max = qMax(0, zone->height() - 2 * marge);
    const int largeur = qMin(souhaitee.width(), largeur_max);
    const int hauteur = qMin(souhaitee.height(), hauteur_max);

    m_est_placement_en_cours = true;
    resize(largeur, hauteur);
    move(qMax(marge, zone->width() - largeur - marge),
         qMax(marge, zone->height() - hauteur - marge));
    raise();
    m_est_placement_en_cours = false;
}

bool PileToasts::eventFilter(QObject *objet, QEvent *evenement)
{
    // Le redimensionnement du parent est la seule chose qui deplace la pile : on l'ecoute
    // ici plutot que de demander a la fenetre de nous appeler.
    if (objet == parentWidget() && evenement->type() == QEvent::Resize
        && !m_est_placement_en_cours) {
        repositionner();
    }
    return QWidget::eventFilter(objet, evenement);
}
