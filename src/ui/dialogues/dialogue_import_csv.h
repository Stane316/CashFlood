#ifndef DIALOGUE_IMPORT_CSV_H
#define DIALOGUE_IMPORT_CSV_H

class QWidget;
class ContexteApplication;

// Parcours d'import CSV : sélection, aperçu, décision de doublons et progression annulable.
class DialogueImportCsv
{
public:
    static void executer(const ContexteApplication &contexte, QWidget *parent);
};

#endif // DIALOGUE_IMPORT_CSV_H
