#pragma once

#include <QObject>
#include <QByteArray>
#include <QList>

#include "../models/mime-part.h"


class QRegularExpression;

class MimeParser : public QObject
{
    Q_OBJECT
public:
    explicit MimeParser(QObject *parent = nullptr);

    QByteArray decodeBody(const QByteArray& rawBody, const QByteArray& encoding);
    MimePart parseMimeNode(const QByteArray& rawData);
    ParsedEmail parseMessage(const QByteArray& rawMessage);

private:
    void collectBodies(const MimePart &part, ParsedEmail &out);

};
