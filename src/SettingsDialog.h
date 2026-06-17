#pragma once

#include "Services/AppSettings.h"

#include <QDialog>

class QCheckBox;
class QComboBox;
class QFontComboBox;
class QKeySequenceEdit;
class QLineEdit;
class QSpinBox;

class SettingsDialog : public QDialog {
    Q_OBJECT
public:
    explicit SettingsDialog(const AppSettings::UiConfig &uiConfig,
                            const McpController::Config &mcpConfig,
                            const QStringList &algorithms,
                            QWidget *parent = nullptr);

    AppSettings::UiConfig uiConfig() const;
    McpController::Config mcpConfig() const;

private:
    QComboBox *m_algorithmCombo = nullptr;
    QComboBox *m_themeCombo = nullptr;
    QFontComboBox *m_fontFamilyCombo = nullptr;
    QSpinBox *m_fontSizeSpin = nullptr;
    QCheckBox *m_reopenLastFile = nullptr;
    QCheckBox *m_markdownPreviewVisible = nullptr;
    QCheckBox *m_preferDefaultKey = nullptr;
    QLineEdit *m_customKey = nullptr;
    QKeySequenceEdit *m_findShortcut = nullptr;
    QKeySequenceEdit *m_replaceShortcut = nullptr;
    QKeySequenceEdit *m_boldShortcut = nullptr;
    QKeySequenceEdit *m_italicShortcut = nullptr;
    QKeySequenceEdit *m_underlineShortcut = nullptr;
    QKeySequenceEdit *m_zoomInShortcut = nullptr;
    QKeySequenceEdit *m_zoomOutShortcut = nullptr;
    QKeySequenceEdit *m_zoomResetShortcut = nullptr;
    QKeySequenceEdit *m_markdownHeading1Shortcut = nullptr;
    QKeySequenceEdit *m_markdownHeading2Shortcut = nullptr;
    QKeySequenceEdit *m_markdownHeading3Shortcut = nullptr;
    QKeySequenceEdit *m_markdownQuoteShortcut = nullptr;
    QKeySequenceEdit *m_markdownBulletListShortcut = nullptr;
    QKeySequenceEdit *m_markdownTaskListShortcut = nullptr;
    QKeySequenceEdit *m_markdownLinkShortcut = nullptr;
    QKeySequenceEdit *m_markdownCodeBlockShortcut = nullptr;
    QKeySequenceEdit *m_markdownStrikethroughShortcut = nullptr;
    QKeySequenceEdit *m_markdownHorizontalRuleShortcut = nullptr;
    QKeySequenceEdit *m_markdownTableShortcut = nullptr;
    QKeySequenceEdit *m_markdownImageShortcut = nullptr;

    QCheckBox *m_mcpEnabled = nullptr;
    QLineEdit *m_mcpEndpoint = nullptr;
    QLineEdit *m_mcpLaunchCommand = nullptr;
    QSpinBox *m_mcpTimeout = nullptr;
};
