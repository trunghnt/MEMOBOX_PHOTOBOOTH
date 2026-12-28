#pragma once

#include <QByteArray>
#include <QList>
#include <QMetaType>
#include <QPair>
#include <QString>
#include <functional>

namespace HttpPost {

using RawHeader = QPair<QByteArray, QByteArray>;
using RawHeaderList = QList<RawHeader>;

enum class ErrorCode {
    None = 0,        // Transport successed
    InvalidRequest,  // Bad url or empty data
    FileError,       // A file to upload could not be opened or read
    Network,         // Connection failed, no respone
    Timeout,         // Timeout
    HttpStatus,      // HTTP status code
    Canceled         // Canceled
};

inline const char* toString(ErrorCode code) {
    switch (code) {
    case ErrorCode::None: return "None";
    case ErrorCode::InvalidRequest: return "InvalidRequest";
    case ErrorCode::FileError: return "FileError";
    case ErrorCode::Network: return "Network";
    case ErrorCode::Timeout: return "Timeout";
    case ErrorCode::HttpStatus: return "HttpStatus";
    case ErrorCode::Canceled: return "Canceled";
    }
    return "Unknown";
}

struct PostResult {
    quint64 requestId = 0;              // Id returned by the post call
    ErrorCode error = ErrorCode::None;  // Coarse classification
    int httpStatusCode = 0;             // 0 when no HTTP response was received.
    QByteArray body;                    // Response body
    RawHeaderList headers;              // Response headers
    int networkError   = 0;             // Raw QNetworkReply::NetworkError value
    QString errorString;                // Human readable description
    bool isSuccess() const
    {
        return error == ErrorCode::None && httpStatusCode >= 200 && httpStatusCode < 300;
    }
};

using FinishedCallback = std::function<void(const PostResult&)>;
using ProgressCallback = std::function<void(quint64 requestId, qint64 bytesSent, qint64 bytesTotal)>;

struct PostOptions {
    int timeoutMs = 30000;
    RawHeaderList headers;
    // Sign the request with the booth HMAC token ("Authorization: Bearer ...").
    // Leave true for every backend call; set false only for a non-backend URL.
    bool authenticate = true;
    FinishedCallback onFinished;
    ProgressCallback onProgress;
};

struct MultipartPart
{
    enum class Kind { Field, File };

    Kind kind = Kind::Field;
    QString name;
    QByteArray data;
    QString filePath;
    QString fileName;
    QByteArray contentType;

    static MultipartPart field(const QString& name,
                               const QByteArray& value,
                               const QByteArray& contentType = QByteArray())
    {
        MultipartPart part;
        part.kind  = Kind::Field;
        part.name = name;
        part.data = value;
        part.contentType = contentType;
        return part;
    }

    static MultipartPart file(const QString& name,
                              const QString& filePath,
                              const QByteArray& contentType = QByteArray(),
                              const QString& fileName = QString())
    {
        MultipartPart part;
        part.kind = Kind::File;
        part.name = name;
        part.filePath = filePath;
        part.fileName = fileName;
        part.contentType = contentType;
        return part;
    }
};

}

Q_DECLARE_METATYPE(HttpPost::PostResult)
