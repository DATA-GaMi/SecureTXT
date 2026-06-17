#include "Crypto/ChaCha20Poly1305CryptoProvider.h"

#include <openssl/evp.h>

namespace {
constexpr int kChaCha20Poly1305KeySize = 32;
constexpr int kChaCha20Poly1305TagSize = 16;
}

QString ChaCha20Poly1305CryptoProvider::algorithmName() const
{
    return "ChaCha20-Poly1305";
}

bool ChaCha20Poly1305CryptoProvider::deriveKey(const QString &password,
                                               const CryptoParams &params,
                                               QByteArray &key,
                                               QString &error) const
{
    key.resize(kChaCha20Poly1305KeySize);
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

bool ChaCha20Poly1305CryptoProvider::encrypt(const QByteArray &plainText,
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

    QByteArray payload;
    payload.resize(plainText.size() + kChaCha20Poly1305TagSize);
    int outLen = 0;
    int finalLen = 0;
    QByteArray tag(kChaCha20Poly1305TagSize, Qt::Uninitialized);

    const bool success =
        EVP_EncryptInit_ex(ctx, EVP_chacha20_poly1305(), nullptr, nullptr, nullptr) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, params.iv.size(), nullptr) == 1 &&
        EVP_EncryptInit_ex(ctx,
                           nullptr,
                           nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()),
                           reinterpret_cast<const unsigned char *>(params.iv.constData())) == 1 &&
        EVP_EncryptUpdate(ctx,
                          reinterpret_cast<unsigned char *>(payload.data()),
                          &outLen,
                          reinterpret_cast<const unsigned char *>(plainText.constData()),
                          plainText.size()) == 1 &&
        EVP_EncryptFinal_ex(ctx,
                            reinterpret_cast<unsigned char *>(payload.data()) + outLen,
                            &finalLen) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx,
                            EVP_CTRL_AEAD_GET_TAG,
                            tag.size(),
                            reinterpret_cast<unsigned char *>(tag.data())) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success) {
        error = "ChaCha20-Poly1305 加密失败。";
        return false;
    }

    payload.resize(outLen + finalLen);
    cipherText = payload + tag;
    return true;
}

bool ChaCha20Poly1305CryptoProvider::decrypt(const QByteArray &cipherText,
                                             const QString &password,
                                             const CryptoParams &params,
                                             QByteArray &plainText,
                                             QString &error) const
{
    if (cipherText.size() < kChaCha20Poly1305TagSize) {
        error = "ChaCha20-Poly1305 密文长度无效。";
        return false;
    }

    QByteArray key;
    if (!deriveKey(password, params, key, error)) {
        return false;
    }

    const QByteArray payload = cipherText.left(cipherText.size() - kChaCha20Poly1305TagSize);
    const QByteArray tag = cipherText.right(kChaCha20Poly1305TagSize);

    EVP_CIPHER_CTX *ctx = EVP_CIPHER_CTX_new();
    if (!ctx) {
        error = "无法创建 OpenSSL 解密上下文。";
        return false;
    }

    plainText.resize(payload.size() + EVP_MAX_BLOCK_LENGTH);
    int outLen = 0;
    int finalLen = 0;

    const bool success =
        EVP_DecryptInit_ex(ctx, EVP_chacha20_poly1305(), nullptr, nullptr, nullptr) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx, EVP_CTRL_AEAD_SET_IVLEN, params.iv.size(), nullptr) == 1 &&
        EVP_DecryptInit_ex(ctx,
                           nullptr,
                           nullptr,
                           reinterpret_cast<const unsigned char *>(key.constData()),
                           reinterpret_cast<const unsigned char *>(params.iv.constData())) == 1 &&
        EVP_DecryptUpdate(ctx,
                          reinterpret_cast<unsigned char *>(plainText.data()),
                          &outLen,
                          reinterpret_cast<const unsigned char *>(payload.constData()),
                          payload.size()) == 1 &&
        EVP_CIPHER_CTX_ctrl(ctx,
                            EVP_CTRL_AEAD_SET_TAG,
                            tag.size(),
                            const_cast<char *>(tag.constData())) == 1 &&
        EVP_DecryptFinal_ex(ctx,
                            reinterpret_cast<unsigned char *>(plainText.data()) + outLen,
                            &finalLen) == 1;

    EVP_CIPHER_CTX_free(ctx);

    if (!success) {
        error = "ChaCha20-Poly1305 解密失败，可能是密码错误、认证失败或文件已损坏。";
        return false;
    }

    plainText.resize(outLen + finalLen);
    return true;
}
