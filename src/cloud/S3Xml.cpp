#include "S3Xml.h"

#include <QXmlStreamReader>
#include <QXmlStreamWriter>

namespace fourclip::S3Xml {

namespace {

// Texto do primeiro elemento `name` (em qualquer nível).
QString firstText(const QByteArray &body, QStringView name)
{
    QXmlStreamReader xml(body);
    while (!xml.atEnd()) {
        if (xml.readNext() == QXmlStreamReader::StartElement && xml.name() == name)
            return xml.readElementText(QXmlStreamReader::IncludeChildElements).trimmed();
    }
    return {};
}

void readPartField(QXmlStreamReader &xml, S3Part &part)
{
    const QString text = xml.readElementText().trimmed();
    if (xml.name() == u"PartNumber")
        part.number = text.toInt();
    else if (xml.name() == u"ETag")
        part.etag = text.toUtf8();
    else if (xml.name() == u"Size")
        part.size = text.toLongLong();
}

S3Part readPart(QXmlStreamReader &xml)
{
    S3Part part;
    while (xml.readNextStartElement())
        readPartField(xml, part);
    return part;
}

} // namespace

QString uploadId(const QByteArray &body)
{
    return firstText(body, u"UploadId");
}

S3PartPage partPage(const QByteArray &body)
{
    S3PartPage page;
    QXmlStreamReader xml(body);
    while (!xml.atEnd()) {
        if (!xml.readNextStartElement())
            continue;
        if (xml.name() == u"Part")
            page.parts.append(readPart(xml));
        else if (xml.name() == u"IsTruncated")
            page.truncated = xml.readElementText().trimmed() == u"true";
        else if (xml.name() == u"NextPartNumberMarker")
            page.nextMarker = xml.readElementText().trimmed();
    }
    return page;
}

S3Error error(const QByteArray &body)
{
    if (!body.contains("<Error"))
        return {};
    return {firstText(body, u"Code"), firstText(body, u"Message")};
}

QByteArray completedEtag(const QByteArray &body)
{
    return firstText(body, u"ETag").toUtf8();
}

QByteArray completeRequest(const QList<S3Part> &parts)
{
    QByteArray body;
    QXmlStreamWriter xml(&body);
    xml.writeStartDocument();
    xml.writeStartElement(QStringLiteral("CompleteMultipartUpload"));
    for (const S3Part &part : parts) {
        xml.writeStartElement(QStringLiteral("Part"));
        xml.writeTextElement(QStringLiteral("PartNumber"), QString::number(part.number));
        xml.writeTextElement(QStringLiteral("ETag"), QString::fromUtf8(part.etag));
        xml.writeEndElement();
    }
    xml.writeEndElement();
    xml.writeEndDocument();
    return body;
}

} // namespace fourclip::S3Xml
