#pragma once

#include <QByteArray>
#include <QString>

struct CryptoParams {
    QByteArray salt;
    QByteArray iv;
    int kdfIterations = 120000;
};

class ICryptoProvider {
public:
    virtual ~ICryptoProvider() = default;

    virtual QString algorithmName() const = 0;
    virtual bool encrypt(const QByteArray &plainText,
                         const QString &password,
                         const CryptoParams &params,
                         QByteArray &cipherText,
                         QString &error) const = 0;
    virtual bool decrypt(const QByteArray &cipherText,
                         const QString &password,
                         const CryptoParams &params,
                         QByteArray &plainText,
                         QString &error) const = 0;
};
