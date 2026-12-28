#include "keypadcontroller.h"
#include "vouchermanage.h"

KeyPadController::KeyPadController(QObject *parent) : QObject(parent), m_inputString("") {}

QString KeyPadController::inputString() const {
    return m_inputString;
}

void KeyPadController::appendDigit(const QString &digit) {
    if(m_inputString.length() < MAX_DIGITS) {
        m_inputString.append(digit);
        emit inputStringChanged();

        // In case we append the tenth number, the signal was emitted to fetch Voucher
        if(m_inputString.length() == MAX_DIGITS) {
            emit maxDigitsReached();
        }
    }
}

void KeyPadController::removeLastDigit() {
    if(!m_inputString.isEmpty()) {
        m_inputString.chop(1); // Cut the last character
        emit inputStringChanged();
    }
}

void KeyPadController::clearAll() {
    if(!m_inputString.isEmpty()) {
        m_inputString.clear();
        emit inputStringChanged();
    }
}

