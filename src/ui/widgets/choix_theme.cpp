// ----------------------------------------------------------------------------
// choix_theme.cpp
// Rôle    : implementation de choix_theme.h.
// Module  : UI / widgets (sprint 05)   Auteur : Stane   Date : 10/12/2026
// ----------------------------------------------------------------------------
#include "ui/widgets/choix_theme.h"

#include <QLabel>
#include <QPainter>
#include <QPainterPath>
#include <QStyle>
#include <QStyleOptionButton>
#include <QVariant>
#include <QVBoxLayout>

#include "ui/jetons.h"
#include "ui/palette.h"
#include "ui/theme.h"

namespace
{
// La géométrie de la vignette. Elle est fixe : c'est une image, pas une mise en page.
const int VIGNETTE_LARGEUR = 84;
const int VIGNETTE_HAUTEUR = 48;
const int VIGNETTE_RAYON = 8;

QColor teinte(const QString &valeur)
{
    return QColor(valeur);
}
} // namespace

// ---------------------------------------------------------------------------
// ApercuApparence
// ---------------------------------------------------------------------------
ApercuApparence::ApercuApparence(Apparence apparence, QWidget *parent)
    : QWidget(parent)
    , m_apparence(apparence)
{
    setFixedSize(VIGNETTE_LARGEUR, VIGNETTE_HAUTEUR);
    // La vignette est une décoration : elle ne prend pas le focus et n'est pas annoncée
    // deux fois (la carte qui la contient l'est déjà).
    setFocusPolicy(Qt::NoFocus);
    setAttribute(Qt::WA_TransparentForMouseEvents, true);
    setAccessibleName(QString());
}

void ApercuApparence::set_apparence(Apparence apparence)
{
    if (m_apparence == apparence) {
        return;
    }
    m_apparence = apparence;
    update();
}

void ApercuApparence::paintEvent(QPaintEvent *)
{
    QPainter pinceau(this);
    pinceau.setRenderHint(QPainter::Antialiasing, true);

    const QRect zone(0, 0, width() - 1, height() - 1);

    if (m_apparence == Apparence::Systeme) {
        // Deux MOITIES franches, séparées par une verticale : c'est la seule vignette qui
        // montre un choix et non une apparence. La première version coupait en diagonale et
        // donnait une tache noire illisible (mesure de la capture du 10/12).
        const int milieu = zone.center().x();
        pinceau.save();
        pinceau.setClipRect(QRect(zone.left(), zone.top(), milieu - zone.left(), zone.height()));
        peindre_vignette(&pinceau, zone, false);
        pinceau.restore();
        pinceau.save();
        pinceau.setClipRect(QRect(milieu, zone.top(), zone.right() - milieu + 1, zone.height()));
        peindre_vignette(&pinceau, zone, true);
        pinceau.restore();
    } else {
        peindre_vignette(&pinceau, zone, m_apparence == Apparence::Sombre);
    }

    // Le cadre : sans lui, la moitié claire se confond avec la surface de la carte en mode
    // clair (mesure : la vignette « Clair » disparaissait).
    pinceau.setPen(QPen(teinte(Theme::bordureInteraction()), 1));
    pinceau.setBrush(Qt::NoBrush);
    pinceau.drawRoundedRect(zone, VIGNETTE_RAYON, VIGNETTE_RAYON);

    if (m_apparence == Apparence::Systeme) {
        // Le trait de la coupure, par-dessus les deux moities.
        pinceau.setPen(QPen(teinte(Theme::bordureInteraction()), 1));
        pinceau.drawLine(zone.center().x(), zone.top() + 2, zone.center().x(), zone.bottom() - 2);
    }

    // L'état actif : un disque d'accent avec une coche, en bas à droite de la vignette.
    if (m_apparence == Apparence::Systeme && parentWidget() != nullptr) {
        // (rien : la carte dit déjà son état par sa bordure)
    }
}

void ApercuApparence::peindre_vignette(QPainter *pinceau, const QRect &zone, bool sombre) const
{
    const Theme::Palette palette = sombre ? Theme::Palette::sombre() : Theme::Palette::claire();

    // Le fond de l'application, une « barre de titre » de surface, puis deux blocs de texte
    // et une touche d'accent : assez pour reconnaître une fenêtre, pas assez pour distraire.
    pinceau->setPen(Qt::NoPen);
    pinceau->setBrush(teinte(palette.fond_application));
    pinceau->drawRoundedRect(zone, VIGNETTE_RAYON, VIGNETTE_RAYON);

    const QRect barre(zone.left() + 8, zone.top() + 8, zone.width() - 16, 9);
    pinceau->setBrush(teinte(palette.fond_surface));
    pinceau->drawRoundedRect(barre, 3, 3);

    // Deux « lignes de texte » : la première longue, la seconde courte.
    pinceau->setBrush(teinte(palette.texte_secondaire));
    pinceau->drawRoundedRect(QRect(zone.left() + 8, zone.top() + 24, zone.width() - 30, 4), 2, 2);
    pinceau->drawRoundedRect(QRect(zone.left() + 8, zone.top() + 32, zone.width() - 44, 4), 2, 2);

    // La touche d'accent : la même que dans l'application (bouton principal, anneau de focus).
    pinceau->setBrush(teinte(palette.accent));
    pinceau->drawRoundedRect(QRect(zone.left() + 8, zone.top() + 42, 26, 6), 3, 3);
}

// ---------------------------------------------------------------------------
// ChoixTheme
// ---------------------------------------------------------------------------
ChoixTheme::ChoixTheme(Apparence apparence, const QString &titre, const QString &explication,
                       QWidget *parent)
    : QAbstractButton(parent)
    , m_apparence(apparence)
{
    setCheckable(true);
    setFocusPolicy(Qt::StrongFocus);
    setCursor(Qt::PointingHandCursor);
    // PAS de hauteur minimale ici. Une première version en imposait une (112 puis 96) : la
    // carte forçait alors plus bas que son contenu, et le titre se peignait PAR-DESSUS la
    // vignette (mesure de la capture du 10/12, « Système » écrit sur son explication). Les
    // trois cartes d'une même rangée prennent de toute façon la hauteur de la plus haute :
    // c'est la disposition qui égalise, pas une constante choisie à la main.
    // heightForWidth : une carte dont le texte se replie ne peut pas annoncer une hauteur
    // fixe. Sans ce drapeau, Qt utilise sizeHint() — calcule sur une largeur qui n'est pas
    // la vraie — et la carte est trop courte : le titre se peint alors par-dessus la
    // vignette (mesure de la capture du 10/12, deux fois de suite).
    QSizePolicy politique(QSizePolicy::Expanding, QSizePolicy::Preferred);
    politique.setHeightForWidth(true);
    setSizePolicy(politique);

    Theme::appliquer_variante(this, QStringLiteral("carteChoix"));

    auto *colonne = new QVBoxLayout(this);
    colonne->setContentsMargins(Jetons::Espace::l, Jetons::Espace::l, Jetons::Espace::l,
                                Jetons::Espace::l);
    colonne->setSpacing(Jetons::Espace::s);

    m_apercu = new ApercuApparence(apparence, this);
    m_apercu->setObjectName(QStringLiteral("apercu_theme"));
    colonne->addWidget(m_apercu, 0, Qt::AlignLeft);

    auto *etiquette_titre = new QLabel(titre, this);
    QFont police = etiquette_titre->font();
    police.setBold(true);
    etiquette_titre->setFont(police);
    Theme::appliquer_variante(etiquette_titre, QStringLiteral("textePrincipal"));
    colonne->addWidget(etiquette_titre);

    auto *etiquette_explication = new QLabel(explication, this);
    etiquette_explication->setObjectName(QStringLiteral("explication_theme"));
    etiquette_explication->setWordWrap(true);
    Theme::appliquer_variante(etiquette_explication, QStringLiteral("etiquetteSecondaire"));
    colonne->addWidget(etiquette_explication);
    m_explication = etiquette_explication;

    m_note = new QLabel(QString(), this);
    m_note->setWordWrap(true);
    Theme::appliquer_variante(m_note, QStringLiteral("etiquetteSecondaire"));
    m_note->setVisible(false);
    colonne->addWidget(m_note);

    colonne->addStretch(1);

    // L'accessibilité n'est pas un supplément : le nom dit ce que la carte propose, la
    // description dit à quoi elle sert, et l'état coché est porté par QAbstractButton.
    setAccessibleName(titre);
    setAccessibleDescription(explication);
    setToolTip(explication);
}

void ChoixTheme::paintEvent(QPaintEvent *)
{
    QStyleOptionButton option;
    option.initFrom(this);
    QPainter pinceau(this);
    pinceau.setRenderHint(QPainter::Antialiasing, true);
    style()->drawPrimitive(QStyle::PE_Widget, &option, &pinceau, this);
}

void ChoixTheme::set_actif(bool actif)
{
    m_actif = actif;
    setChecked(actif);
    // Propriété lue par la feuille (`QAbstractButton[variante="carteChoix"][actif="true"]`).
    // Le repolish est indispensable : Qt évalue les sélecteurs d'attribut au polissage, et
    // une propriété posée après show() ne changerait rien sans lui (mesure du 09/12/2026,
    // reproduite dans theme.cpp pour les variantes).
    setProperty("actif", QVariant(actif));
    if (style() != nullptr) {
        style()->unpolish(this);
        style()->polish(this);
    }
    update();
}

void ChoixTheme::set_note(const QString &note)
{
    m_note->setText(note);
    m_note->setVisible(!note.isEmpty());
    // La note passe de vide à deux lignes : sans ce rappel, la carte garde la hauteur
    // calculée sans elle et ses enfants se chevauchent (mesure du 1440 x 900 : la vignette
    // du choix « Système » par-dessus son titre).
    updateGeometry();
    if (parentWidget() != nullptr && parentWidget()->layout() != nullptr) {
        parentWidget()->layout()->invalidate();
    }
}

void ChoixTheme::set_indisponible(bool indisponible)
{
    // La carte reste cliquable : choisir « Système » sur une machine qui ne sait pas le
    // lire doit rester possible (la préférence est alors enregistrée et suivie dès que la
    // machine pourra la lire). Ce qui change, c'est ce qu'on DIT.
    m_apercu->set_apparence(m_apparence);
    set_note(indisponible ? tr("Détection impossible sur ce système : le mode clair "
                                        "s'applique.")
                          : QString());
}

// ---------------------------------------------------------------------------
// Mode compact
// ---------------------------------------------------------------------------
void ChoixTheme::definir_compact(bool compact)
{
    // En colonne étroite (page Réglages repliée sur trois colonnes), l'aperçu et la phrase
    // d'explication ne tiennent pas : la vignette de 84 px et le texte de 40 px de large se
    // chevauchent. On garde le titre, la marque de sélection et la note « thème actif » —
    // c'est-à-dire tout ce qui porte l'information, la vignette n'étant qu'une illustration.
    if (m_apercu != nullptr) {
        m_apercu->setVisible(!compact);
    }
    if (m_explication != nullptr) {
        m_explication->setVisible(!compact);
    }
    m_compact = compact;

    // La carte elle-meme ne demande plus la largeur de la vignette : en colonne etroite elle
    // se contente de son titre.
    updateGeometry();
}
