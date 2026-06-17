#include "Crypto/CryptoProviderRegistry.h"
#include "Crypto/AesCbcCryptoProvider.h"
#include "Crypto/AesCtrCryptoProvider.h"
#include "Crypto/ChaCha20CryptoProvider.h"
#include "Crypto/ChaCha20Poly1305CryptoProvider.h"

CryptoProviderRegistry::CryptoProviderRegistry()
{
    QSharedPointer<ICryptoProvider> aes(new AesCbcCryptoProvider());
    m_providers.insert(aes->algorithmName(), aes);
    QSharedPointer<ICryptoProvider> aesCtr(new AesCtrCryptoProvider());
    m_providers.insert(aesCtr->algorithmName(), aesCtr);
    QSharedPointer<ICryptoProvider> chacha20(new ChaCha20CryptoProvider());
    m_providers.insert(chacha20->algorithmName(), chacha20);
    QSharedPointer<ICryptoProvider> chacha20Poly1305(new ChaCha20Poly1305CryptoProvider());
    m_providers.insert(chacha20Poly1305->algorithmName(), chacha20Poly1305);
}

const ICryptoProvider *CryptoProviderRegistry::provider(const QString &name) const
{
    auto it = m_providers.constFind(name);
    if (it == m_providers.constEnd()) {
        return nullptr;
    }
    return it.value().data();
}

QStringList CryptoProviderRegistry::algorithms() const
{
    return m_providers.keys();
}
