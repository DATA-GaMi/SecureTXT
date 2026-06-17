#pragma once

#include <QDialog>

class QLineEdit;
class QRadioButton;

class PasswordDialog : public QDialog {
    Q_OBJECT
public:
    struct Result {
        bool accepted = false;
        bool useDefaultKey = true;
        QString password;
    };

    explicit PasswordDialog(const QString &title,
                            const QString &message,
                            bool preferDefaultKey,
                            QWidget *parent = nullptr);

    Result result() const;

    static QString defaultPassword();

private slots:
    void updateUiState();

private:
    QRadioButton *m_defaultRadio = nullptr;
    QRadioButton *m_customRadio = nullptr;
    QLineEdit *m_customPassword = nullptr;
};
