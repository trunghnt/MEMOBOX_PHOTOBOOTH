#ifndef KEYPADCONTROLLER_H
#define KEYPADCONTROLLER_H

#include <QObject>
#include <QString>
#include <QtQml/qqml.h>

class KeyPadController : public QObject
{
    Q_OBJECT
    QML_ELEMENT
    QML_SINGLETON

    Q_PROPERTY(QString inputString READ inputString NOTIFY inputStringChanged)

public:
    explicit KeyPadController(QObject *parent = nullptr);
    QString inputString() const;
    Q_INVOKABLE void appendDigit(const QString &digit);
    Q_INVOKABLE void removeLastDigit();
    Q_INVOKABLE void clearAll();

public slots:

signals:
    void inputStringChanged();
    void maxDigitsReached();

private:
    QString m_inputString;
    static const int MAX_DIGITS = 10;

};

#endif // KEYPADCONTROLLER_H
