#pragma once

#include "Mcp/McpController.h"

#include <QSettings>

class AppSettings {
public:
    struct UiConfig {
        QString defaultAlgorithm = "AES-256-CBC";
        QString themeName = "VS Code Dark";
        QString editorFontFamily = "Consolas";
        int editorFontSize = 12;
        bool reopenLastFile = true;
        bool markdownPreviewVisible = true;
        bool preferDefaultKey = true;
        QString customKey;
        QString shortcutFind = "Ctrl+F";
        QString shortcutReplace = "Ctrl+H";
        QString shortcutBold = "Ctrl+B";
        QString shortcutItalic = "Ctrl+I";
        QString shortcutUnderline = "Ctrl+U";
        QString shortcutZoomIn = "Ctrl+=";
        QString shortcutZoomOut = "Ctrl+-";
        QString shortcutZoomReset = "Ctrl+0";
        QString shortcutMarkdownHeading1 = "Ctrl+1";
        QString shortcutMarkdownHeading2 = "Ctrl+2";
        QString shortcutMarkdownHeading3 = "Ctrl+3";
        QString shortcutMarkdownQuote = "Ctrl+Shift+Q";
        QString shortcutMarkdownBulletList = "Ctrl+Shift+L";
        QString shortcutMarkdownTaskList = "Ctrl+Shift+X";
        QString shortcutMarkdownLink = "Ctrl+K";
        QString shortcutMarkdownCodeBlock = "Ctrl+Shift+K";
        QString shortcutMarkdownStrikethrough = "Ctrl+Shift+S";
        QString shortcutMarkdownHorizontalRule = "Ctrl+Alt+-";
        QString shortcutMarkdownTable = "Ctrl+Alt+T";
        QString shortcutMarkdownImage = "Ctrl+Shift+I";
    };

    AppSettings();

    UiConfig uiConfig() const;
    McpController::Config mcpConfig() const;
    bool hasShownWelcome() const;

    void saveUiConfig(const UiConfig &config);
    void saveMcpConfig(const McpController::Config &config);
    void setShownWelcome(bool shown);

private:
    mutable QSettings m_settings;
};
