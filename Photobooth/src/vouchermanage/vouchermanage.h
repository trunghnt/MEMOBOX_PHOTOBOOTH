#ifndef VOUCHERMANAGE_H
#define VOUCHERMANAGE_H

#include <QObject>
#include <QByteArray>
#include <QVariantList>

class GetApiClient;

class VoucherManage : public QObject
{
    Q_OBJECT
    Q_PROPERTY(QVariantList vouchers READ vouchers NOTIFY vouchersChanged)
    Q_PROPERTY(bool isLoading READ isLoading NOTIFY isLoadingChanged)
    Q_PROPERTY(QString lastCode READ lastCode NOTIFY lastCodeChanged)

public:
    explicit VoucherManage(GetApiClient *api, QObject *parent = nullptr);

    QVariantList vouchers() const { return m_vouchers; }
    bool isLoading() const { return m_isLoading; }
    QString lastCode() const { return m_lastCode; }

    // Chỉ giữ lại đúng 3 tham số theo yêu cầu logic mới
    Q_INVOKABLE void fetchVouchers(const QString &code);

signals:
    void vouchersChanged();
    void isLoadingChanged();
    void errorOccurred(const QString &errorMsg);
    void voucherNotFound();
    void lastCodeChanged();

private:
    void onReplyFinished(const QByteArray &data);

    GetApiClient *m_api;
    QVariantList m_vouchers;
    bool m_isLoading;
    QString m_lastCode;

    void setIsLoading(bool loading);
};

#endif // VOUCHERMANAGE_H
