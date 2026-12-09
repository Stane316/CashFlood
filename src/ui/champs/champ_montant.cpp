// ---------------------------------------------------------------------------
// champ_montant.cpp
// Rôle : implémentation de champ_montant.h.
// Module : correctif C14   Auteur : Stane   Date : 13/12/2026
// ---------------------------------------------------------------------------
#include "champ_montant.h"

#include <QApplication>
#include <QClipboard>
#include <QEvent>
#include <QKeyEvent>
#include <QLabel>
#include <QLineEdit>
#include <QTimer>

namespace {

// Durée d'affichage du message : assez pour être lu, assez court pour ne pas rester
// sous les yeux d'un utilisateur qui a déjà corrigé sa frappe.
const int DUREE_MESSAGE_MS = 4000;

// Séparateurs de milliers admis dans un montant : ceux que formater_montant() produit
// et ceux qu'un clavier peut taper.
const QChar INSECABLE(0x00A0);
const QChar FINE_INSECABLE(0x202F);

} // namespace

// ---------------------------------------------------------------------------
// ValidateurMontant
// ---------------------------------------------------------------------------
ValidateurMontant::ValidateurMontant(bool autoriser_negatif, QObject *parent)
    : QValidator(parent)
    , m_accepte_negatif(autoriser_negatif)
{
}

bool ValidateurMontant::caractere_admis(QChar caractere)
{
    return caractere.isDigit() || caractere == QLatin1Char(' ') || caractere == INSECABLE
           || caractere == FINE_INSECABLE;
}

bool ValidateurMontant::texte_admis(const QString &texte, bool autoriser_negatif)
{
    // Les champs sont remplis par formater_montant(), qui ecrit « 1 500 FCFA ». Le
    // suffixe est donc une donnee du produit, pas une frappe : on le tolere ici, et
    // ChampMontant le retire au premier clic (on saisit des chiffres, pas une unite).
    QString saisie = texte;
    const QString suffixe = QStringLiteral("FCFA");
    if (saisie.trimmed().endsWith(suffixe, Qt::CaseInsensitive)) {
        saisie = saisie.trimmed();
        saisie.chop(suffixe.size());
        saisie = saisie.trimmed();
    }

    for (int i = 0; i < saisie.size(); ++i) {
        const QChar caractere = saisie.at(i);
        // Le signe moins n'est admis qu'en tete, et seulement quand le champ l'accepte :
        // une deuxieme occurrence (« 5-000 ») est refusee comme n'importe quelle lettre.
        const bool signe = autoriser_negatif && i == 0 && caractere == QLatin1Char('-');
        if (!signe && !caractere_admis(caractere)) {
            return false;
        }
    }
    return true;
}

bool ValidateurMontant::montant_nul(const QString &texte)
{
    for (const QChar caractere : texte) {
        // Un chiffre different de zero rend le montant non nul ; les separateurs, eux,
        // ne changent rien.
        if (caractere.isDigit() && caractere != QLatin1Char('0')) {
            return false;
        }
    }
    return true;
}

QValidator::State ValidateurMontant::validate(QString &saisie, int &position) const
{
    Q_UNUSED(position)

    // Champ vide : intermediaire, jamais invalide. Sinon, on interdirait de vider un
    // champ deja rempli (la touche Retour arriere n'aurait plus d'effet visible).
    if (saisie.isEmpty()) {
        return Intermediate;
    }

    // Un seul caractere refuse suffit : on ne "nettoie" pas la saisie a la place de
    // l'utilisateur, on la refuse et on le lui dit (le message, c'est ChampMontant).
    if (!texte_admis(saisie, m_accepte_negatif)) {
        return Invalid;
    }

    return Acceptable;
}

// ---------------------------------------------------------------------------
// ChampMontant
// ---------------------------------------------------------------------------
ChampMontant::ChampMontant(QLineEdit *champ, QLabel *message, bool autoriser_negatif)
    : QObject(champ)
    , m_champ(champ)
    , m_message(message)
    , m_accepte_negatif(autoriser_negatif)
{
    if (m_champ == nullptr) {
        return;
    }

    m_champ->setValidator(new ValidateurMontant(m_accepte_negatif, m_champ));
    m_champ->installEventFilter(this);
    connect(m_champ, &QLineEdit::textChanged, this, [this](const QString &) {
        surveiller_texte();
    });

    m_minuteur = new QTimer(this);
    m_minuteur->setSingleShot(true);
    m_minuteur->setInterval(DUREE_MESSAGE_MS);
    connect(m_minuteur, &QTimer::timeout, this, &ChampMontant::effacer_message);
}

ChampMontant *ChampMontant::installer(QLineEdit *champ, QLabel *message,
                                      bool autoriser_negatif)
{
    if (champ == nullptr) {
        return nullptr;
    }
    return new ChampMontant(champ, message, autoriser_negatif);
}

void ChampMontant::refuser(QChar caractere)
{
    ++m_refus;
    if (m_message != nullptr) {
        // Message demande par Stane (13/12/2026) : le refus ne doit pas etre muet.
        m_message->setText(tr("Veuillez n'entrer que des chiffres : les lettres et les "
                              "symboles ne sont pas acceptés dans un montant."));
        m_message->setVisible(true);
        if (m_minuteur != nullptr) {
            m_minuteur->start();   // relance le compte a rebours a chaque refus
        }
    }
    emit caractere_refuse(QString(caractere));
}

void ChampMontant::effacer_message()
{
    if (m_minuteur != nullptr) {
        m_minuteur->stop();
    }
    if (m_message != nullptr) {
        m_message->clear();
        m_message->setVisible(false);
    }
}

void ChampMontant::surveiller_texte()
{
    // Une saisie redevenue propre efface le message du refus precedent : le message ne
    // reste jamais affiche devant un champ correct.
    if (m_champ != nullptr && ValidateurMontant::texte_admis(m_champ->text(), m_accepte_negatif)) {
        if (m_message != nullptr && m_message->isVisible()) {
            effacer_message();
        }
    }
}

void ChampMontant::verifier_saisie_collée()
{
    // Ctrl+V : le validateur refuserait le collage, sans un mot. On regarde donc le
    // presse-papiers AVANT, pour pouvoir dire pourquoi rien ne se passe.
    const QString colle = QApplication::clipboard()->text();
    if (!colle.isEmpty() && !ValidateurMontant::texte_admis(colle, m_accepte_negatif)) {
        refuser(QChar());
    }
}

bool ChampMontant::eventFilter(QObject *objet, QEvent *evenement)
{
    if (objet != m_champ || evenement == nullptr) {
        return QObject::eventFilter(objet, evenement);
    }

    // Au premier clic, le suffixe « FCFA » quitte le champ : on y saisit un montant, pas
    // une unite. Sans cela, taper un chiffre a la fin donnerait « 1 500 FCFA7 ».
    if (evenement->type() == QEvent::FocusIn) {
        const QString texte = m_champ->text();
        if (texte.trimmed().endsWith(QStringLiteral("FCFA"), Qt::CaseInsensitive)) {
            QString chiffres = texte;
            chiffres.remove(QStringLiteral("FCFA"), Qt::CaseInsensitive);
            m_champ->setText(chiffres.trimmed());
            m_champ->setCursorPosition(m_champ->text().size());
        }
    }

    if (evenement->type() == QEvent::KeyPress) {
        auto *touche = static_cast<QKeyEvent *>(evenement);

        // Les raccourcis (Ctrl+C, Ctrl+V, Ctrl+A...) passent : ils ne tapent aucun
        // caractere dans le champ.
        if (touche->modifiers().testFlag(Qt::ControlModifier)) {
            if (touche->key() == Qt::Key_V) {
                verifier_saisie_collée();
            }
            return QObject::eventFilter(objet, evenement);
        }

        // Touches qui ne produisent pas de texte : navigation, effacement, Entree, Echap.
        const QString texte = touche->text();
        if (texte.isEmpty()) {
            return QObject::eventFilter(objet, evenement);
        }

        for (int i = 0; i < texte.size(); ++i) {
            const QChar caractere = texte.at(i);
            // Le premier caractere d'un champ vide peut etre le signe moins d'un solde.
            const bool signe_de_tete = m_accepte_negatif && m_champ->text().isEmpty()
                                       && i == 0 && caractere == QLatin1Char('-');
            if (!signe_de_tete && !ValidateurMontant::caractere_admis(caractere)) {
                refuser(caractere);
                // La touche est consommee : le caractere n'entre jamais dans le champ,
                // donc aucun montant invalide ne peut etre enregistre.
                return true;
            }
        }
    }

    return QObject::eventFilter(objet, evenement);
}
