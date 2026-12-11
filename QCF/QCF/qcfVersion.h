#pragma once

// QCF version, used by the About dialog, QApplication and the exe's
// version resource (QCF.rc). Change it here only.
#define QCF_VERSION_MAJOR 1
#define QCF_VERSION_MINOR 0
#define QCF_VERSION_PATCH 0

#define QCF_STRINGIFY_(x) #x
#define QCF_STRINGIFY(x) QCF_STRINGIFY_(x)
#define QCF_VERSION_STRING \
    QCF_STRINGIFY(QCF_VERSION_MAJOR) "." QCF_STRINGIFY(QCF_VERSION_MINOR) "." QCF_STRINGIFY(QCF_VERSION_PATCH)
