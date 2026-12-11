#include "qcfAboutDialog.h"
#include "qcfVersion.h"

#include <QApplication>
#include <QDesktopServices>
#include <QDialogButtonBox>
#include <QHBoxLayout>
#include <QLabel>
#include <QMessageBox>
#include <QPushButton>
#include <QUrl>
#include <QVBoxLayout>

const char* qcfAboutDialog::GitHubUrl = "https://github.com/gokberkozcicek/qcf";
const char* qcfAboutDialog::DonationUrl = "https://github.com/sponsors/gokberkozcicek";

qcfAboutDialog::qcfAboutDialog(QWidget* parent)
    : QDialog(parent)
{
    setWindowTitle("About QCF");
    setModal(true);

    auto* icon = new QLabel(this);
    icon->setPixmap(QApplication::windowIcon().pixmap(96, 96));
    icon->setAlignment(Qt::AlignTop);

    auto* text = new QLabel(this);
    text->setTextFormat(Qt::RichText);
    text->setOpenExternalLinks(true);
    text->setWordWrap(true);
    text->setText(QString(
        "<h2 style='margin-bottom:2px'>QCF &ndash; Quick Cold Forging</h2>"
        "<p style='margin-top:0'>Version " QCF_VERSION_STRING "</p>"
        "<p>QCF is a <b>free</b> program for designing cold forging sequences. Its aim is "
        "to let you lay out the stations of a part quickly, from the cut-off to the "
        "finished shape, and check that the volume is kept from station to station.</p>"
        "<p>Each station is a stack of simple sections (cylinder, truncated cone, pointed "
        "cone, cone with tip, hexagonal prism with chamfers and fillets); punch and die "
        "sections are cut from the work piece. The parts are shown in 3D with section "
        "views, top views and dimensions.</p>"
        "<p>If you would like to support its development, you can make a donation or "
        "give the project a star on <a href='%1'>GitHub</a>.</p>"
        "<p><b>Developer:</b> Burak G&ouml;kberk &Ouml;z&ccedil;i&ccedil;ek</p>"
        "<p><b>Requests and suggestions:</b> <a href='mailto:gokberkozcicek@gmail.com'>gokberkozcicek@gmail.com</a></p>"
        "<p><b>GitHub:</b> <a href='%1'>%1</a></p>"
        "<p style='color:#555'>Built with Qt, Open CASCADE and VTK.</p>").arg(GitHubUrl));
    text->setMinimumWidth(420);

    auto* top = new QHBoxLayout;
    top->addWidget(icon);
    top->addSpacing(12);
    top->addWidget(text, 1);

    // Donation button, coffee-style.
    auto* donate = new QPushButton(QString::fromUtf8("\xE2\x99\xA5  Make a donation"), this);
    donate->setCursor(Qt::PointingHandCursor);
    donate->setStyleSheet(
        "QPushButton { background: #FFDD00; color: #1a1a1a; font-weight: bold; border: 1px solid #c9ad00;"
        " border-radius: 6px; padding: 6px 16px; }"
        "QPushButton:hover { background: #ffe633; }");
    connect(donate, &QPushButton::clicked, this, [this]()
    {
        if (QString(DonationUrl).isEmpty())
        {
            QMessageBox::information(this, "Make a donation", "The donation page is not set up yet.");
            return;
        }
        QDesktopServices::openUrl(QUrl(DonationUrl));
    });

    auto* github = new QPushButton(QString::fromUtf8("\xE2\x98\x85  Star on GitHub"), this);
    connect(github, &QPushButton::clicked, this, []() { QDesktopServices::openUrl(QUrl(GitHubUrl)); });

    auto* buttons = new QDialogButtonBox(QDialogButtonBox::Close, this);
    connect(buttons, &QDialogButtonBox::rejected, this, &QDialog::reject);

    auto* bottom = new QHBoxLayout;
    bottom->addWidget(donate);
    bottom->addWidget(github);
    bottom->addStretch(1);
    bottom->addWidget(buttons);

    auto* layout = new QVBoxLayout(this);
    layout->addLayout(top);
    layout->addSpacing(8);
    layout->addLayout(bottom);
}
