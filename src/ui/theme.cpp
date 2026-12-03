// ----------------------------------------------------------------------------
// theme.cpp
// Role : la feuille de style de l'application (voir theme.h).
// Module : UI (assemblage M8)   Date : 02/12/2026
// ----------------------------------------------------------------------------
#include "theme.h"

#include <QStyle>
#include <QWidget>

QString Theme::feuille_de_style()
{
    return QStringLiteral(R"(
/* --- Base --------------------------------------------------------------- */
QWidget {
    color: #111827;
    font-family: "Segoe UI", "Noto Sans", "DejaVu Sans", sans-serif;
    font-size: 14px;
}

QMainWindow, QWidget#zoneCentrale, QWidget#PageComptes { background: #f4f6fb; }

/* --- Barre laterale ----------------------------------------------------- */
QFrame#barreLaterale { background: #151a23; border: none; }

QLabel#nomApplication {
    color: #ffffff; font-size: 20px; font-weight: 700;
    padding: 22px 20px 4px 20px;
}
QLabel#sousTitreApplication {
    color: #8b95a5; font-size: 11px; letter-spacing: 1px;
    padding: 0 20px 18px 20px;
}

QPushButton#boutonNavigation {
    background: transparent; border: none; border-radius: 8px;
    color: #b6bec9; text-align: left; padding: 11px 16px; margin: 2px 12px;
    font-size: 14px;
}
QPushButton#boutonNavigation:hover { background: #1f2632; color: #ffffff; }
QPushButton#boutonNavigation:checked {
    background: #4f46e5; color: #ffffff; font-weight: 600;
}
QPushButton#boutonNavigation:disabled { color: #4b5563; }

QLabel#piedLaterale { color: #6b7280; font-size: 11px; padding: 12px 20px 18px 20px; }

/* --- En-tete de page ----------------------------------------------------- */
QLabel#titrePage   { font-size: 24px; font-weight: 700; color: #111827; }
QLabel#sousTitrePage { font-size: 13px; color: #6b7280; }

/* --- Dialogues ---------------------------------------------------------- */
QDialog { background: #f4f6fb; }
QLabel { color: #111827; }
QLabel#etiquetteErreur { color: #b91c1c; font-size: 13px; font-weight: 600; }

/* --- Cartes ------------------------------------------------------------- */
QFrame#carte {
    background: #ffffff; border: 1px solid #e5e7eb; border-radius: 12px;
}

/* --- Page comptes ------------------------------------------------------- */
/* La liste des comptes et les boutons a variante sont styles par
   Theme::appliquer_variante() : une feuille posee sur QApplication n'est pas
   reprise de facon fiable pour ces widgets (mesure : la liste restait blanche
   et le bouton principal sans fond). Les couleurs restent definies ici. */
QLabel#nomCompte    { font-size: 15px; font-weight: 600; color: #111827; }
QLabel#soldeCompte  { font-size: 15px; font-weight: 700; }
QLabel#soldeTotal   { font-size: 22px; font-weight: 700; color: #111827; }
QLabel#etiquetteSecondaire { font-size: 12px; color: #6b7280; }
QLabel#etiquetteListeVide  { font-size: 13px; color: #6b7280; }

/* --- Boutons ------------------------------------------------------------ */
QPushButton {
    background: #ffffff; border: 1px solid #d1d5db; border-radius: 8px;
    padding: 8px 16px; color: #111827;
}
QPushButton:hover  { background: #f9fafb; border-color: #9ca3af; }
QPushButton:pressed { background: #f3f4f6; }
QPushButton:disabled { color: #9ca3af; border-color: #e5e7eb; background: #f9fafb; }

/* --- Champs ------------------------------------------------------------- */
QLineEdit, QSpinBox, QComboBox, QDateEdit {
    background: #ffffff; border: 1px solid #d1d5db; border-radius: 8px;
    padding: 8px 10px; selection-background-color: #4f46e5;
}
QLineEdit:focus, QSpinBox:focus, QComboBox:focus, QDateEdit:focus {
    border: 1px solid #4f46e5;
}
QLabel#etiquetteErreur { color: #b91c1c; font-size: 13px; }

/* --- Barre d'etat ------------------------------------------------------- */
QStatusBar { background: #ffffff; border-top: 1px solid #e5e7eb; color: #6b7280; }
QStatusBar::item { border: none; }
)");
}

void Theme::appliquer_variante(QWidget *widget, const QString &variante)
{
    if (widget == nullptr)
        return;

    QString feuille;
    if (variante == QLatin1String("boutonPrincipal")) {
        feuille = QStringLiteral(
                      "QPushButton { background: %1; border: 1px solid %1; border-radius: 8px;"
                      " color: #ffffff; font-weight: 600; padding: 8px 16px; }"
                      "QPushButton:hover { background: #4338ca; border-color: #4338ca; }"
                      "QPushButton:disabled { background: #c7d2fe; border-color: #c7d2fe;"
                      " color: #ffffff; }")
                      .arg(accent());
    } else if (variante == QLatin1String("boutonDanger")) {
        feuille = QStringLiteral(
                      "QPushButton { background: %1; border: 1px solid %1; border-radius: 8px;"
                      " color: #ffffff; font-weight: 600; padding: 8px 16px; }"
                      "QPushButton:hover { background: #991b1b; border-color: #991b1b; }"
                      "QPushButton:disabled { background: #fecaca; border-color: #fecaca;"
                      " color: #ffffff; }")
                      .arg(negatif());
    } else if (variante == QLatin1String("soldeTotal")) {
        feuille = QStringLiteral(
                      "QLabel { background: %1; border: 1px solid %2; border-radius: 10px;"
                      " padding: 14px 18px; font-size: 20px; font-weight: 700; color: %3; }")
                      .arg(fondSurface(), bordure(), textePrincipal());
    } else if (variante == QLatin1String("listeCartes")) {
        // Chaque compte est une carte : fond blanc, bord discret, coins arrondis,
        // survol et selection discrets. La liste elle-meme laisse voir la page.
        feuille = QStringLiteral(
                      "QListWidget { background: transparent; border: none; outline: 0;"
                      " padding: 2px 0; }"
                      "QListWidget::item { background: %1; border: 1px solid %2;"
                      " border-radius: 10px; margin: 3px 2px; }"
                      "QListWidget::item:hover { border: 1px solid #c7d2fe; }"
                      "QListWidget::item:selected { background: #eef2ff; border: 1px solid %3; }")
                      .arg(fondSurface(), bordure(), accent());
    } else if (variante == QLatin1String("soldePositif")) {
        feuille = QStringLiteral("QLabel { color: %1; font-size: 15px; font-weight: 700; }")
                      .arg(positif());
    } else if (variante == QLatin1String("soldeNegatif")) {
        feuille = QStringLiteral("QLabel { color: %1; font-size: 15px; font-weight: 700; }")
                      .arg(negatif());
    } else if (variante == QLatin1String("etiquetteSecondaire")) {
        feuille = QStringLiteral("QLabel { color: %1; font-size: 12px; }").arg(texteSecondaire());
    } else if (variante == QLatin1String("etiquetteErreur")) {
        feuille = QStringLiteral("QLabel { color: %1; font-size: 13px; }").arg(negatif());
    }

    widget->setStyleSheet(feuille);
}
