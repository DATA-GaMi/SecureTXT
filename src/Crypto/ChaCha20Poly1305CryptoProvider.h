#pragma once

#include "Crypto/ICryptoProvider.h"

class ChaCha20Poly1305CryptoProvider : public ICryptoProvider {
public:
    QString algorithmName() const override;
    bool encrypt(const QByteArray &plainText,
                 const QString &password,
                 const CryptoParams &params,
                 QByteArray &cipherText,
                 QString &error) const override;
    bool decrypt(const QByteArray &cipherText,
                 const QString &password,
                 const CryptoParams &params,
                 QByteArray &plainText,
                 QString &error) const override;

private:
    bool deriveKey(const QString &password,
                   const CryptoParams &params,
                   QByteArray &key,
                   QString &error) const;
};
