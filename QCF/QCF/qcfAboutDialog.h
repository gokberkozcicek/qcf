#pragma once

#include <QDialog>

// About QCF: what the tool does, the developer, the GitHub page and a
// donation button.
class qcfAboutDialog : public QDialog
{
public:
    explicit qcfAboutDialog(QWidget* parent = nullptr);

    static const char* GitHubUrl;
    // Donation page (GitHub Sponsors). Empty: the button says it is not
    // set up yet.
    static const char* DonationUrl;
};
