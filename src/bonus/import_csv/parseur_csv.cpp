// ----------------------------------------------------------------------------
// parseur_csv.cpp
// S14 — analyse déterministe du dialecte exporté (sans SQL, sans Widgets).
// ----------------------------------------------------------------------------
#include "parseur_csv.h"

#include <QTextCodec>

namespace
{
void ajouter_enregistrement(ImportCsv::ResultatAnalyse *resultat, QStringList *champs,
                            QString *champ, int numero)
{
    champs->append(*champ);
    champ->clear();
    ImportCsv::Enregistrement enregistrement;
    enregistrement.numero = numero;
    enregistrement.champs = *champs;
    resultat->enregistrements.append(enregistrement);
    champs->clear();
}
}

QStringList ImportCsv::en_tete_attendue()
{
    QStringList en_tete;
    en_tete << QStringLiteral("Date") << QStringLiteral("Type")
            << QStringLiteral("Catégorie") << QStringLiteral("Compte")
            << QStringLiteral("Montant") << QStringLiteral("Description");
    return en_tete;
}

ImportCsv::ResultatAnalyse ImportCsv::analyser(const QByteArray &octets)
{
    ResultatAnalyse resultat;
    QTextCodec::ConverterState etat;
    QTextCodec *codec = QTextCodec::codecForName("UTF-8");
    if (codec == nullptr) {
        resultat.erreurs.append({0, QStringLiteral("Le décodeur UTF-8 est indisponible.")});
        return resultat;
    }
    QString texte = codec->toUnicode(octets.constData(), octets.size(), &etat);
    if (etat.invalidChars != 0) {
        resultat.erreurs.append({0, QStringLiteral("Le fichier contient des octets UTF-8 invalides.")});
        return resultat;
    }
    if (!texte.isEmpty() && texte.at(0) == QChar(0xFEFF)) {
        texte.remove(0, 1); // un BOM initial et un seul
    }

    QStringList champs;
    QString champ;
    bool dans_guillemets = false;
    bool apres_guillemets = false;
    bool debut_champ = true;
    int numero_enregistrement = 1;
    bool contenu_en_cours = false;

    for (int i = 0; i < texte.size(); ++i) {
        const QChar c = texte.at(i);
        contenu_en_cours = true;

        if (dans_guillemets) {
            if (c == QLatin1Char('"')) {
                if (i + 1 < texte.size() && texte.at(i + 1) == QLatin1Char('"')) {
                    champ += QLatin1Char('"');
                    ++i;
                } else {
                    dans_guillemets = false;
                    apres_guillemets = true;
                }
            } else {
                // Les CR/LF cités font partie de la valeur : ne pas les normaliser.
                champ += c;
            }
            continue;
        }

        if (apres_guillemets) {
            if (c == QLatin1Char(';')) {
                champs.append(champ);
                champ.clear();
                apres_guillemets = false;
                debut_champ = true;
                continue;
            }
            if (c == QLatin1Char('\r') || c == QLatin1Char('\n')) {
                if (c == QLatin1Char('\r') && i + 1 < texte.size()
                    && texte.at(i + 1) == QLatin1Char('\n')) {
                    ++i;
                }
                ajouter_enregistrement(&resultat, &champs, &champ, numero_enregistrement++);
                apres_guillemets = false;
                debut_champ = true;
                contenu_en_cours = false;
                continue;
            }
            resultat.erreurs.append({numero_enregistrement,
                                     QStringLiteral("Caractère inattendu après un champ cité.")});
            return resultat;
        }

        if (c == QLatin1Char('"')) {
            if (!debut_champ) {
                resultat.erreurs.append({numero_enregistrement,
                                         QStringLiteral("Guillemet inattendu dans un champ non cité.")});
                return resultat;
            }
            dans_guillemets = true;
            debut_champ = false;
            continue;
        }
        if (c == QLatin1Char(';')) {
            champs.append(champ);
            champ.clear();
            debut_champ = true;
            continue;
        }
        if (c == QLatin1Char('\r') || c == QLatin1Char('\n')) {
            if (c == QLatin1Char('\r') && i + 1 < texte.size()
                && texte.at(i + 1) == QLatin1Char('\n')) {
                ++i;
            }
            ajouter_enregistrement(&resultat, &champs, &champ, numero_enregistrement++);
            debut_champ = true;
            contenu_en_cours = false;
            continue;
        }

        champ += c;
        debut_champ = false;
    }

    if (dans_guillemets) {
        resultat.erreurs.append({numero_enregistrement,
                                 QStringLiteral("Champ cité non terminé avant la fin du fichier.")});
        return resultat;
    }
    if (contenu_en_cours || !champs.isEmpty() || !champ.isEmpty() || apres_guillemets) {
        ajouter_enregistrement(&resultat, &champs, &champ, numero_enregistrement);
    }

    if (resultat.enregistrements.isEmpty()) {
        resultat.erreurs.append({0, QStringLiteral("Le fichier CSV est vide.")});
        return resultat;
    }
    if (resultat.enregistrements.first().champs != en_tete_attendue()) {
        resultat.erreurs.append({1, QStringLiteral("L’en-tête ne correspond pas au format CSV CashFlood attendu.")});
        return resultat;
    }
    resultat.est_complet = true;
    for (int i = 1; i < resultat.enregistrements.size(); ++i) {
        if (resultat.enregistrements.at(i).champs.size() != en_tete_attendue().size()) {
            resultat.erreurs.append({resultat.enregistrements.at(i).numero,
                                     QStringLiteral("Le nombre de colonnes doit être exactement six.")});
        }
    }
    resultat.est_valide = resultat.erreurs.isEmpty();
    return resultat;
}
