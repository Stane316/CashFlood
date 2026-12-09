// ----------------------------------------------------------------------------
// dialogue_saisie_rapide.cpp
// Rôle : Boîte de saisie rapide native
// Module : S12 (N-5)   Auteur : équipe Ca$hfl00d
// ----------------------------------------------------------------------------
#include "dialogue_saisie_rapide.h"
#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QVBoxLayout>
DialogueSaisieRapide::DialogueSaisieRapide(QWidget *parent) : QDialog(parent)
{
    setWindowTitle(tr("Saisie rapide"));
    auto *disposition = new QVBoxLayout(this);
    auto *aide = new QLabel(tr("Décrivez une opération, par exemple : taxi 1500 hier"), this);
    aide->setWordWrap(true); disposition->addWidget(aide);
    m_phrase = new QLineEdit(this); m_phrase->setObjectName(QStringLiteral("phrase_saisie_rapide"));
    m_phrase->setAccessibleName(tr("Description de l'opération")); disposition->addWidget(m_phrase);
    auto *boutons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel, this);
    connect(boutons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(boutons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    disposition->addWidget(boutons); resize(480, sizeHint().height()); m_phrase->setFocus();
}
QString DialogueSaisieRapide::phrase() const { return m_phrase->text(); }
