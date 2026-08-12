#include "services/ExifReader.h"

#include <QFile>
#include <QDebug>

#include "easyexif/exif.h"

namespace pa::services {

ExifReader::Result ExifReader::read(const QString &imagePath) const
{
    Result result;
    result.record.path = imagePath;

    QFile file(imagePath);
    if (!file.open(QIODevice::ReadOnly)) {
        qDebug() << "Cannot read file:" << imagePath;
        return result; // parsed == false; record carries only the path
    }
    const QByteArray bytes = file.readAll();

    easyexif::EXIFInfo info;
    const int code = info.parseFrom(
        reinterpret_cast<const unsigned char *>(bytes.constData()),
        static_cast<unsigned>(bytes.size()));
    if (code != PARSE_EXIF_SUCCESS) {
        qDebug() << "Error parsing EXIF data, code" << code;
    }
    result.parsed = (code == PARSE_EXIF_SUCCESS);

    domain::ImageRecord &r = result.record;
    r.make              = QString::fromStdString(info.Make);
    r.model             = QString::fromStdString(info.Model);
    r.software          = QString::fromStdString(info.Software);
    r.bitsPerSample     = info.BitsPerSample;
    r.width             = static_cast<int>(info.ImageWidth);
    r.height            = static_cast<int>(info.ImageHeight);
    r.description       = QString::fromStdString(info.ImageDescription);
    r.orientation       = info.Orientation;
    r.copyright         = QString::fromStdString(info.Copyright);
    r.dateTime          = QString::fromStdString(info.DateTime);
    r.dateTimeOriginal  = QString::fromStdString(info.DateTimeOriginal);
    r.dateTimeDigitized = QString::fromStdString(info.DateTimeDigitized);
    r.subSecond         = QString::fromStdString(info.SubSecTimeOriginal);

    // Store exposure as the shutter-speed denominator (0.004 s -> 250 for
    // "1/250 s"); guard against division by zero / undefined behaviour.
    r.exposure = (info.ExposureTime > 1e-9)
                     ? static_cast<int>(1.0 / info.ExposureTime)
                     : 0;

    r.fStop            = info.FNumber;
    r.iso              = info.ISOSpeedRatings;
    r.subjectDistance  = info.SubjectDistance;
    r.exposureBias     = info.ExposureBiasValue;
    r.flash            = info.Flash;
    r.meteringMode     = info.MeteringMode;
    r.focalLength      = info.FocalLength;
    r.focalLength35mm  = info.FocalLengthIn35mm;
    r.latitude         = info.GeoLocation.Latitude;
    r.longitude        = info.GeoLocation.Longitude;
    r.altitude         = info.GeoLocation.Altitude;
    r.minFocalLength   = info.LensInfo.FocalLengthMin;
    r.maxFocalLength   = info.LensInfo.FocalLengthMax;
    r.minFStop         = info.LensInfo.FStopMin;
    r.maxFStop         = info.LensInfo.FStopMax;
    r.lensMake         = QString::fromStdString(info.LensInfo.Make);
    r.lensModel        = QString::fromStdString(info.LensInfo.Model);

    return result;
}

} // namespace pa::services
