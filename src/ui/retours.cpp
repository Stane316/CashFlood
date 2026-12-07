// ----------------------------------------------------------------------------
// retours.cpp
// Role : implementation de retours.h.
// Module : M8-U, lot U-4   Auteur : Stane   Date : 03/12/2026
// ----------------------------------------------------------------------------
#include "retours.h"

#include <QGraphicsOpacityEffect>
#include <QHBoxLayout>
#include <QLabel>
#include <QPropertyAnimation>
#include <QPushButton>
#include <QTimer>
#include <QVBoxLayout>

#include "ui/composants.h"
#include "ui/jetons.h"
#include "ui/theme.h"

// --------------------------------------------------------------- MessageAction

MessageAction::MessageAction(QWidget *parent)
    : QFrame(parent)
{
    setObjectName(QStringLiteral("messageAction"));
    setVisible(false);

    auto *disposition = new QHBoxLayout(this);
    disposition->setContentsMargins(Jetons::Espace::m, Jetons::Espace::s,
                                    Jetons::Espace::m, Jetons::Espace::s);
    disposition->setSpacing(Jetons::Espace::s);

    m_icone = new QLabel(this);
    m_icone->setFixedSize(Jetons::Icone::petite, Jetons::Icone::petite);

    m_texte = new QLabel(this);
    m_texte->setWordWrap(true);

    disposition->addWidget(m_icone);
    disposition->addWidget(m_texte, 1);

    m_opacite = new QGraphicsOpacityEffect(this);
    m_opacite->setOpacity(0.0);
    setGraphicsEffect(m_opacite);

    m_animation = new QPropertyAnimation(m_opacite, "opacity", this);
    m_animation->setDuration(Jetons::Mouvement::rapide);

    m_minuteur = new QTimer(this);
    m_minuteur->setSingleShot(true);
    m_minuteur->setInterval(Jetons::Mouvement::maintien);
    connect(m_minuteur, &QTimer::timeout, this, &MessageAction::masquer);
}

void MessageAction::afficher(const QString &texte, Type type)
{
    m_texte->setText(texte);

    Icones::Nom nom = Icones::Nom::Succes;
    QString variante = QStringLiteral("messageSucces");
    if (type == Type::Avertissement) {
        nom = Icones::Nom::Attention;
        variante = QStringLiteral("messageAvertissement");
    } else if (type == Type::Erreur) {
        nom = Icones::Nom::Erreur;
        variante = QStringLiteral("messageErreur");
    }

    Theme::appliquer_variante(this, variante);
    m_texte->setTextFormat(Qt::PlainText);
    m_icone->setPixmap(Icones::pixmap(nom, Jetons::Icone::petite, QColor(Theme::textePrincipal())));

    setVisible(true);
    m_opacite->setOpacity(0.0);
    m_animation->stop();
    m_animation->setStartValue(0.0);
    m_animation->setEndValue(1.0);
    m_animation->setDuration(Jetons::Mouvement::rapide);
    m_animation->start();

    m_minuteur->start();     // 3 s : le message ne s'installe pas
}

void MessageAction::masquer()
{
    if (!isVisible())
        return;

    m_animation->stop();
    m_animation->setStartValue(m_opacite->opacity());
    m_animation->setEndValue(0.0);
    m_animation->setDuration(Jetons::Mouvement::normal);
    m_animation->start();
    // On ne masque le widget qu'a la fin : sinon la disparition est brutale.
    connect(m_animation, &QPropertyAnimation::finished, this, [this]() {
        if (m_opacite->opacity() < 0.01)
            setVisible(false);
    }, Qt::UniqueConnection);
}

// -------------------------------------------------------------------- EtatVide

EtatVide::EtatVide(const QString &titre,
                   const QString &explication,
                   const QString &action,
                   Icones::Nom icone,
                   QWidget *parent)
    : QWidget(parent)
{
    // Un QWidget nu ne peint pas le fond de sa feuille de style : sans cette
    // option, la carte resterait transparente (mesure du 03/12).
    setObjectName(QStringLiteral("etatVide"));
    setAttribute(Qt::WA_StyledBackground, true);

    auto *disposition = new QVBoxLayout(this);
    disposition->setContentsMargins(Jetons::Espace::xxl, Jetons::Espace::xl,
                                    Jetons::Espace::xxl, Jetons::Espace::xl);
    disposition->setSpacing(Jetons::Espace::m);

    auto *pictogramme = new QLabel(this);
    pictogramme->setPixmap(Icones::pixmap(icone, Jetons::Espace::xxl,
                                          QColor(Theme::texteSecondaire())));
    pictogramme->setAlignment(Qt::AlignCenter);

    auto *titre_label = new QLabel(titre, this);
    titre_label->setObjectName(QStringLiteral("titreEtatVide"));
    titre_label->setAlignment(Qt::AlignCenter);

    auto *explication_label = new QLabel(explication, this);
    explication_label->setObjectName(QStringLiteral("explicationEtatVide"));
    explication_label->setAlignment(Qt::AlignCenter);
    explication_label->setWordWrap(true);
    // Largeur de lecture fixe + hauteur calculee : mesure du 03/12, un QLabel a
    // retour a la ligne place dans une disposition verticale recoit la hauteur de
    // son sizeHint (deux lignes) et la TROISIEME est coupee. On donne donc la
    // largeur, puis on demande a la police la hauteur reelle du texte a cette
    // largeur. C'est deterministe, et cela suit la traduction.
    explication_label->setFixedWidth(480);
    const int hauteur_texte = explication_label->fontMetrics()
                                  .boundingRect(QRect(0, 0, 480, 10000), Qt::TextWordWrap, explication)
                                  .height() + Jetons::Espace::xs;
    explication_label->setMinimumHeight(hauteur_texte);

    m_bouton = new QPushButton(action, this);
    Composants::habiller_bouton(m_bouton, Composants::Variante::Principal, Icones::Nom::Ajouter);
    connect(m_bouton, &QPushButton::clicked, this, &EtatVide::action_demandee);

    disposition->addStretch(1);
    disposition->addWidget(pictogramme, 0, Qt::AlignHCenter);
    disposition->addWidget(titre_label, 0, Qt::AlignHCenter);
    disposition->addWidget(explication_label, 0, Qt::AlignHCenter);
    disposition->addSpacing(Jetons::Espace::s);
    disposition->addWidget(m_bouton, 0, Qt::AlignHCenter);
    disposition->addStretch(1);
}
