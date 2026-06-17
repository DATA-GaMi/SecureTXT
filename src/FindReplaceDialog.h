#pragma once

#include <QDialog>

class QCheckBox;
class QLineEdit;
class QLabel;
class QPushButton;

class FindReplaceDialog : public QDialog {
    Q_OBJECT
public:
    struct Options {
        bool caseSensitive = false;
        bool wholeWord = false;
        bool useRegex = false;
    };

    explicit FindReplaceDialog(QWidget *parent = nullptr);

    QString findText() const;
    QString replaceText() const;
    Options options() const;
    void setResultText(const QString &text);
    void setPreviewText(const QString &text);

signals:
    void findNextRequested();
    void replaceRequested();
    void replaceAllRequested();
    void criteriaChanged();

private:
    QLineEdit *m_findEdit = nullptr;
    QLineEdit *m_replaceEdit = nullptr;
    QCheckBox *m_caseSensitive = nullptr;
    QCheckBox *m_wholeWord = nullptr;
    QCheckBox *m_regex = nullptr;
    QLabel *m_previewLabel = nullptr;
    QLabel *m_resultLabel = nullptr;
};
