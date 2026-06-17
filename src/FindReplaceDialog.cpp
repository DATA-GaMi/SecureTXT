#include "FindReplaceDialog.h"

#include <QCheckBox>
#include <QDialogButtonBox>
#include <QGridLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <QLineEdit>
#include <QPushButton>
#include <QVBoxLayout>

FindReplaceDialog::FindReplaceDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("查找和替换");
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    setModal(false);
    resize(560, 240);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(16, 16, 16, 16);
    layout->setSpacing(12);

    auto *grid = new QGridLayout();
    grid->setHorizontalSpacing(10);
    grid->setVerticalSpacing(10);

    m_findEdit = new QLineEdit();
    m_replaceEdit = new QLineEdit();
    m_findEdit->setPlaceholderText("查找");
    m_replaceEdit->setPlaceholderText("替换");
    m_findEdit->setClearButtonEnabled(true);
    m_replaceEdit->setClearButtonEnabled(true);

    grid->addWidget(new QLabel("查找"), 0, 0);
    grid->addWidget(m_findEdit, 0, 1, 1, 3);
    grid->addWidget(new QLabel("替换"), 1, 0);
    grid->addWidget(m_replaceEdit, 1, 1, 1, 3);
    layout->addLayout(grid);

    auto *optionsRow = new QHBoxLayout();
    optionsRow->setSpacing(12);
    m_caseSensitive = new QCheckBox("区分大小写");
    m_wholeWord = new QCheckBox("整词匹配");
    m_regex = new QCheckBox("正则表达式");
    optionsRow->addWidget(m_caseSensitive);
    optionsRow->addWidget(m_wholeWord);
    optionsRow->addWidget(m_regex);
    optionsRow->addStretch();
    layout->addLayout(optionsRow);

    auto *actionRow = new QHBoxLayout();
    actionRow->setSpacing(8);
    auto *findButton = new QPushButton("查找下一个");
    auto *replaceButton = new QPushButton("替换");
    auto *replaceAllButton = new QPushButton("全部替换");
    auto *closeButton = new QPushButton("关闭");
    connect(findButton, &QPushButton::clicked, this, &FindReplaceDialog::findNextRequested);
    connect(replaceButton, &QPushButton::clicked, this, &FindReplaceDialog::replaceRequested);
    connect(replaceAllButton, &QPushButton::clicked, this, &FindReplaceDialog::replaceAllRequested);
    connect(closeButton, &QPushButton::clicked, this, &QDialog::close);
    actionRow->addWidget(findButton);
    actionRow->addWidget(replaceButton);
    actionRow->addWidget(replaceAllButton);
    actionRow->addStretch();
    actionRow->addWidget(closeButton);
    layout->addLayout(actionRow);

    m_previewLabel = new QLabel("共 0 个匹配");
    m_previewLabel->setObjectName("subtleLabel");
    layout->addWidget(m_previewLabel);

    m_resultLabel = new QLabel("就绪");
    layout->addWidget(m_resultLabel);

    connect(m_findEdit, &QLineEdit::textChanged, this, &FindReplaceDialog::criteriaChanged);
    connect(m_replaceEdit, &QLineEdit::textChanged, this, &FindReplaceDialog::criteriaChanged);
    connect(m_caseSensitive, &QCheckBox::toggled, this, &FindReplaceDialog::criteriaChanged);
    connect(m_wholeWord, &QCheckBox::toggled, this, &FindReplaceDialog::criteriaChanged);
    connect(m_regex, &QCheckBox::toggled, this, &FindReplaceDialog::criteriaChanged);
}

QString FindReplaceDialog::findText() const
{
    return m_findEdit->text();
}

QString FindReplaceDialog::replaceText() const
{
    return m_replaceEdit->text();
}

FindReplaceDialog::Options FindReplaceDialog::options() const
{
    Options opts;
    opts.caseSensitive = m_caseSensitive->isChecked();
    opts.wholeWord = m_wholeWord->isChecked();
    opts.useRegex = m_regex->isChecked();
    return opts;
}

void FindReplaceDialog::setResultText(const QString &text)
{
    m_resultLabel->setText(text);
}

void FindReplaceDialog::setPreviewText(const QString &text)
{
    m_previewLabel->setText(text);
}
