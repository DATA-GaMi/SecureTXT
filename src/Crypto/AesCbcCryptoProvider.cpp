#include "Crypto/AesCbcCryptoProvider.h"

#include <openssl/evp.h>
#include <openssl/rand.h>

namespace {
constexpr int kAes256KeySize = 32;
constexpr int kAesBlockSize = 16;
}

QString AesCbcCryptoProvider::algorithmName() const
{
    return "AES-256-CBC";
}

bool AesCbcCryptoProvider::deriveKey(const QString &password,
                                     const CryptoParams &params,
                                     QByteArray &key,
                                     QString &error) const
{
    key.resize(kAes256KeySize);
    const auto passwordUtf8 = password.toUtf8();
    const int ok = PKCS5_PBKDF2_HMAC(passwordUtf8.constData(),
                                     passwordUtf8.size(),
                                     reinterpret_cast<const unsigned char *>(params.salt.constData()),
                                     params.salt.size(),
                                     params.kdfIterations,
                                     EVP_sha256(),
                                     key.size(),
                                     reinterpret_cast<unsigned char *>(key.data()));
    if (ok != 1) {
        error = "PBKDF2 密钥派生失败。";
        return false;
    }
    return true;
}

bool AesCbcCryptoProvider::encrypt(const QByteArray &plainText,
                                   const QString &password,
                                   const CryptoParams &params,
                                   QByteArray &cipherText,
                                   QString &error) const
{
    QByteArray key;
    if (!deriveKey(password, params, key, error)) {
        return false;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        error = "无法创建 OpenSSL 加密上下文。";
        return false;
    }

    cipherText.resize(plainText.size() + kAesBlockSize);
    int outLen1 = 0;
    int outLen2 = 0;

    const bool success =
        EVP_EncryptInit_ex(ctx,
                           EVP_aes_256_cbc(),
                           nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()),
                           reinterpret_cast<const unsigned char *>(params.iv.constData())) == 1 &&
        EVP_EncryptUpdate(ctx,
                          reinterpret_cast<unsigned char *>(cipherText.data()),
                          &outLen1,
                          reinterpret_cast<const unsigned char *>(plainText.constData()),
                          plainText.size()) == 1 &&
        EVP_EncryptFinal_ex(ctx,
                            reinterpret_cast<unsigned char *>(cipherText.data()) + outLen1,
                            &outLen2) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success) {
        error = "AES-CBC 加密失败。";
        return false;
    }

    cipherText.resize(outLen1 + outLen2);
    return true;
}

bool AesCbcCryptoProvider::decrypt(const QByteArray &cipherText,
                                   const QString &password,
                                   const CryptoParams &params,
                                   QByteArray &plainText,
                                   QString &error) const
{
    QByteArray key;
    if (!deriveKey(password, params, key, error)) {
        return false;
    }

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        error = "无法创建 OpenSSL 解密上下文。";
        return false;
    }

    plainText.resize(cipherText.size());
    int outLen1 = 0;
    int outLen2 = 0;

    const bool success =
        EVP_DecryptInit_ex(ctx,
                           EVP_aes_256_cbc(),
                           nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()),
                           reinterpret_cast<const unsigned char *>(params.iv.constData())) == 1 &&
        EVP_DecryptUpdate(ctx,
                          reinterpret_cast<unsigned char *>(plainText.data()),
                          &outLen1,
                          reinterpret_cast<const unsigned char *>(cipherText.constData()),
                          cipherText.size()) == 1 &&
        EVP_DecryptFinal_ex(ctx,
                            reinterpret_cast<unsigned char *>(plainText.data()) + outLen1,
                            &outLen2) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success) {
        error = "AES-CBC 解密失败，可能是密码错误或文件已损坏。";
        return false;
    }

    plainText.resize(outLen1 + outLen2);
    return true;
}
