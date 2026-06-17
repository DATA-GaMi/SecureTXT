#include "Services/AppSettings.h"

AppSettings::AppSettings()
    : m_settings("SecureTXT", "SecureTXT")
{
}

AppSettings::UiConfig AppSettings::uiConfig() const
{
    UiConfig config;
    config.defaultAlgorithm = m_settings.value("ui/defaultAlgorithm", config.defaultAlgorithm).toString();
    config.themeName = m_settings.value("ui/themeName", config.themeName).toString();
    config.editorFontFamily = m_settings.value("ui/editorFontFamily", config.editorFontFamily).toString();
    config.editorFontSize = m_settings.value("ui/editorFontSize", config.editorFontSize).toInt();
    config.reopenLastFile = m_settings.value("ui/reopenLastFile", config.reopenLastFile).toBool();
    config.markdownPreviewVisible = m_settings.value("ui/markdownPreviewVisible", config.markdownPreviewVisible).toBool();
    config.preferDefaultKey = m_settings.value("ui/preferDefaultKey", config.preferDefaultKey).toBool();
    config.customKey = m_settings.value("ui/customKey", config.customKey).toString();
    config.shortcutFind = m_settings.value("ui/shortcutFind", config.shortcutFind).toString();
    config.shortcutReplace = m_settings.value("ui/shortcutReplace", config.shortcutReplace).toString();
    config.shortcutBold = m_settings.value("ui/shortcutBold", config.shortcutBold).toString();
    config.shortcutItalic = m_settings.value("ui/shortcutItalic", config.shortcutItalic).toString();
    config.shortcutUnderline = m_settings.value("ui/shortcutUnderline", config.shortcutUnderline).toString();
    config.shortcutZoomIn = m_settings.value("ui/shortcutZoomIn", config.shortcutZoomIn).toString();
    config.shortcutZoomOut = m_settings.value("ui/shortcutZoomOut", config.shortcutZoomOut).toString();
    config.shortcutZoomReset = m_settings.value("ui/shortcutZoomReset", config.shortcutZoomReset).toString();
    config.shortcutMarkdownHeading1 = m_settings.value("ui/shortcutMarkdownHeading1", config.shortcutMarkdownHeading1).toString();
    config.shortcutMarkdownHeading2 = m_settings.value("ui/shortcutMarkdownHeading2", config.shortcutMarkdownHeading2).toString();
    config.shortcutMarkdownHeading3 = m_settings.value("ui/shortcutMarkdownHeading3", config.shortcutMarkdownHeading3).toString();
    config.shortcutMarkdownQuote = m_settings.value("ui/shortcutMarkdownQuote", config.shortcutMarkdownQuote).toString();
    config.shortcutMarkdownBulletList = m_settings.value("ui/shortcutMarkdownBulletList", config.shortcutMarkdownBulletList).toString();
    config.shortcutMarkdownTaskList = m_settings.value("ui/shortcutMarkdownTaskList", config.shortcutMarkdownTaskList).toString();
    config.shortcutMarkdownLink = m_settings.value("ui/shortcutMarkdownLink", config.shortcutMarkdownLink).toString();
    config.shortcutMarkdownCodeBlock = m_settings.value("ui/shortcutMarkdownCodeBlock", config.shortcutMarkdownCodeBlock).toString();
    config.shortcutMarkdownStrikethrough = m_settings.value("ui/shortcutMarkdownStrikethrough", config.shortcutMarkdownStrikethrough).toString();
    config.shortcutMarkdownHorizontalRule = m_settings.value("ui/shortcutMarkdownHorizontalRule", config.shortcutMarkdownHorizontalRule).toString();
    config.shortcutMarkdownTable = m_settings.value("ui/shortcutMarkdownTable", config.shortcutMarkdownTable).toString();
    config.shortcutMarkdownImage = m_settings.value("ui/shortcutMarkdownImage", config.shortcutMarkdownImage).toString();
    return config;
}

McpController::Config AppSettings::mcpConfig() const
{
    McpController::Config config;
    config.enabled = m_settings.value("mcp/enabled", config.enabled).toBool();
    config.endpoint = m_settings.value("mcp/endpoint", config.endpoint).toString();
    config.launchCommand = m_settings.value("mcp/launchCommand", config.launchCommand).toString();
    config.connectTimeoutMs = m_settings.value("mcp/connectTimeoutMs", config.connectTimeoutMs).toInt();
    return config;
}

bool AppSettings::hasShownWelcome() const
{
    return m_settings.value("ui/hasShownWelcome", false).toBool();
}

void AppSettings::saveUiConfig(const UiConfig &config)
{
    m_settings.setValue("ui/defaultAlgorithm", config.defaultAlgorithm);
    m_settings.setValue("ui/themeName", config.themeName);
    m_settings.setValue("ui/editorFontFamily", config.editorFontFamily);
    m_settings.setValue("ui/editorFontSize", config.editorFontSize);
    m_settings.setValue("ui/reopenLastFile", config.reopenLastFile);
    m_settings.setValue("ui/markdownPreviewVisible", config.markdownPreviewVisible);
    m_settings.setValue("ui/preferDefaultKey", config.preferDefaultKey);
    m_settings.setValue("ui/customKey", config.customKey);
    m_settings.setValue("ui/shortcutFind", config.shortcutFind);
    m_settings.setValue("ui/shortcutReplace", config.shortcutReplace);
    m_settings.setValue("ui/shortcutBold", config.shortcutBold);
    m_settings.setValue("ui/shortcutItalic", config.shortcutItalic);
    m_settings.setValue("ui/shortcutUnderline", config.shortcutUnderline);
    m_settings.setValue("ui/shortcutZoomIn", config.shortcutZoomIn);
    m_settings.setValue("ui/shortcutZoomOut", config.shortcutZoomOut);
    m_settings.setValue("ui/shortcutZoomReset", config.shortcutZoomReset);
    m_settings.setValue("ui/shortcutMarkdownHeading1", config.shortcutMarkdownHeading1);
    m_settings.setValue("ui/shortcutMarkdownHeading2", config.shortcutMarkdownHeading2);
    m_settings.setValue("ui/shortcutMarkdownHeading3", config.shortcutMarkdownHeading3);
    m_settings.setValue("ui/shortcutMarkdownQuote", config.shortcutMarkdownQuote);
    m_settings.setValue("ui/shortcutMarkdownBulletList", config.shortcutMarkdownBulletList);
    m_settings.setValue("ui/shortcutMarkdownTaskList", config.shortcutMarkdownTaskList);
    m_settings.setValue("ui/shortcutMarkdownLink", config.shortcutMarkdownLink);
    m_settings.setValue("ui/shortcutMarkdownCodeBlock", config.shortcutMarkdownCodeBlock);
    m_settings.setValue("ui/shortcutMarkdownStrikethrough", config.shortcutMarkdownStrikethrough);
    m_settings.setValue("ui/shortcutMarkdownHorizontalRule", config.shortcutMarkdownHorizontalRule);
    m_settings.setValue("ui/shortcutMarkdownTable", config.shortcutMarkdownTable);
    m_settings.setValue("ui/shortcutMarkdownImage", config.shortcutMarkdownImage);
}

void AppSettings::saveMcpConfig(const McpController::Config &config)
{
    m_settings.setValue("mcp/enabled", config.enabled);
    m_settings.setValue("mcp/endpoint", config.endpoint);
    m_settings.setValue("mcp/launchCommand", config.launchCommand);
    m_settings.setValue("mcp/connectTimeoutMs", config.connectTimeoutMs);
}

void AppSettings::setShownWelcome(bool shown)
{
    m_settings.setValue("ui/hasShownWelcome", shown);
}
