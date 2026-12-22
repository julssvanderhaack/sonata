// Ajustes (Ctrl+,): theme, fonts, corners and window buttons, applied as they change.
#pragma once
#include <QDialog>

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(QWidget *parent = nullptr);

signals:
    void changed();   // Settings has new values, already saved
};
