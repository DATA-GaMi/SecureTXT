#include "PasswordDialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QLineEdit>
#include <QRadioButton>
#include <QVBoxLayout>

PasswordDialog::PasswordDialog(const QString &title,
                               const QString &message,
                               bool preferDefaultKey,
                               QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle(title);
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setModal(true);
    resize(420, 240);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(20, 20, 20, 20);
    layout->setSpacing(14);

    auto *label = new QLabel(message);
    label->setWordWrap(true);
    layout->addWidget(label);

    m_defaultRadio = new QRadioButton("使用内置密钥");
    m_customRadio = new QRadioButton("使用自定义密钥");
    m_defaultRadio->setChecked(preferDefaultKey);
    m_customRadio->setChecked(!preferDefaultKey);
    layout->addWidget(m_defaultRadio);
    layout->addWidget(m_customRadio);

    m_customPassword = new QLineEdit();
    m_customPassword->setPlaceholderText("输入自定义加密密钥");
    m_customPassword->setEchoMode(QLineEdit::Password);
    layout->addWidget(m_customPassword);

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok | QDialogButtonBox::Cancel);
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);
    layout->addStretch();
    layout->addWidget(buttons);

    connect(m_defaultRadio, &QRadioButton::toggled, this, &PasswordDialog::updateUiState);
    connect(m_customRadio, &QRadioButton::toggled, this, &PasswordDialog::updateUiState);

    updateUiState();
}

PasswordDialog::Result PasswordDialog::result() const
{
    Result data;
    data.accepted = (const_cast<PasswordDialog *>(this)->exec() == QDialog::Accepted);
    data.useDefaultKey = m_defaultRadio->isChecked();
    data.password = data.useDefaultKey ? defaultPassword() : m_customPassword->text();
    return data;
}

QString PasswordDialog::defaultPassword()
{
    return "Secure@_TXT";
}

void PasswordDialog::updateUiState()
{
    m_customPassword->setEnabled(m_customRadio->isChecked());
}
