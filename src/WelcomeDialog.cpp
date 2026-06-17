#include "WelcomeDialog.h"

#include <QDialogButtonBox>
#include <QLabel>
#include <QPushButton>
#include <QVBoxLayout>

WelcomeDialog::WelcomeDialog(QWidget *parent)
    : QDialog(parent)
{
    setWindowTitle("欢迎使用 SecureTXT");
    setWindowFlag(Qt::WindowContextHelpButtonHint, false);
    resize(520, 320);

    auto *layout = new QVBoxLayout(this);
    layout->setContentsMargins(24, 24, 24, 24);
    layout->setSpacing(16);

    auto *title = new QLabel("欢迎使用 SecureTXT");
    title->setObjectName("panelTitle");
    auto *summary = new QLabel("SecureTXT 是一个支持普通文本、富文本、Markdown 和文件级加密的安全记事本。"
                               "\n\n首版已经支持多标签编辑、Markdown 工具、AES / ChaCha20 系列算法，以及可供外部 AI 接入的 MCP Server。"
                               "\n\n你可以直接新建安全文档，也可以拖放 `.detxt` / `.demd` 文件进行读取。");
    summary->setObjectName("panelText");
    summary->setWordWrap(true);

    auto *hint = new QLabel("这个欢迎窗口只会在首次启动时显示一次。");
    hint->setObjectName("subtleLabel");

    auto *buttons = new QDialogButtonBox(QDialogButtonBox::Ok);
    buttons->button(QDialogButtonBox::Ok)->setText("开始使用");
    connect(buttons, &QDialogButtonBox::accepted, this, &QDialog::accept);

    layout->addWidget(title);
    layout->addWidget(summary, 1);
    layout->addWidget(hint);
    layout->addWidget(buttons);
}
