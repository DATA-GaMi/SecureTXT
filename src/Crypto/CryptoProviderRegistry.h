#pragma once

#include "Crypto/ICryptoProvider.h"

#include <QMap>
#include <QSharedPointer>

class CryptoProviderRegistry {
public:
    CryptoProviderRegistry();

    const ICryptoProvider *provider(const QString &name) const;
    QStringList algorithms() const;

private:
    QMap<QString, QSharedPointer<ICryptoProvider>> m_providers;
};
