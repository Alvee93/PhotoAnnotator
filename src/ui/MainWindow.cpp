#include "ui/MainWindow.h"
#include "ui_mainwindow.h"

#include <QComboBox>
#include <QCoreApplication>
#include <QDir>
#include <QFileDialog>
#include <QFileSystemModel>
#include <QHeaderView>
#include <QMessageBox>
#include <QPixmap>
#include <QSqlQueryModel>
#include <QStringList>
#include <QUrl>
#include <QWebEngineProfile>
#include <QWebEngineView>

#include <opencv2/core/core.hpp>
#include <opencv2/imgproc/imgproc.hpp>

#include "app/AppConfig.h"
#include "domain/ImageRecord.h"
#include "ui/LicenseDialog.h"

namespace pa::ui {

namespace {
/// Convert a QPixmap to a 3-channel BGR cv::Mat for OpenCV.
cv::Mat qPixmapToCvMat(const QPixmap &pixmap)
{
    QImage img = pixmap.toImage().convertToFormat(QImage::Format_RGB888);
    cv::Mat rgb(img.height(), img.width(), CV_8UC3, img.bits(),
                static_cast<size_t>(img.bytesPerLine()));
    cv::Mat bgr;
    cv::cvtColor(rgb, bgr, CV_RGB2BGR); // deep-copies into BGR order
    return bgr;
}
} // namespace

MainWindow::MainWindow(QWidget *parent)
    : QMainWindow(parent)
    , ui(new ::Ui::MainWindow)
    , m_db(app::AppConfig::databasePath())
{
    ui->setupUi(this);

    const QString root = app::AppConfig::browseRootPath();

    m_dirModel = new QFileSystemModel(this); // directory model on the tree view
    m_dirModel->setFilter(QDir::NoDotAndDotDot | QDir::AllDirs);
    m_dirModel->setRootPath(root);
    ui->treeView->setModel(m_dirModel);
    ui->treeView->hideColumn(1); // hide size/type/date columns
    ui->treeView->hideColumn(2);
    ui->treeView->hideColumn(3);

    m_fileModel = new QFileSystemModel(this); // file model on the list view
    m_fileModel->setFilter(QDir::NoDotAndDotDot | QDir::Files);
    m_fileModel->setRootPath(root);
    m_fileModel->setNameFilters(app::AppConfig::imageNameFilters());
    m_fileModel->setNameFilterDisables(false);
    ui->listView->setModel(m_fileModel);

    m_db.ensureSchema();
    refreshComboBoxes();

    ui->textEdit_device_code->setVisible(false);
}

MainWindow::~MainWindow()
{
    if (ui && ui->mView_login) {
        ui->mView_login->stop();
        ui->mView_login->setHtml("");
    }
    delete ui;
    // m_dirModel / m_fileModel are parented to this and freed by Qt.
}

void MainWindow::on_treeView_clicked(const QModelIndex &index)
{
    const QString path = m_dirModel->fileInfo(index).absoluteFilePath();
    ui->listView->setRootIndex(m_fileModel->setRootPath(path));
    m_folderPath = path;
}

void MainWindow::on_listView_clicked(const QModelIndex &index)
{
    if (m_folderPath.isEmpty()) {
        return;
    }
    const QString filename = m_fileModel->fileInfo(index).absoluteFilePath();
    QPixmap pix(filename);
    ui->imgLabel->setPixmap(
        pix.scaled(ui->imgLabel->width(), ui->imgLabel->height(), Qt::KeepAspectRatio));
    m_currentImage = filename;
}

void MainWindow::on_quickBrowse_clicked()
{
    QFileDialog dialog(this);
    dialog.setNameFilter(tr("Images(*.jpg *.png *.xpm)"));
    dialog.setViewMode(QFileDialog::Detail);
    const QString filePath = QFileDialog::getOpenFileName(
        this, tr("Open Images"), "", tr("Image Files (*jpg *png *bmp)"));

    m_currentImage = filePath;
    QPixmap pix(filePath);
    ui->imgLabel->setPixmap(
        pix.scaled(ui->imgLabel->width(), ui->imgLabel->height(), Qt::KeepAspectRatio));
}

void MainWindow::on_pushButton_clicked()
{
    if (m_currentImage.isEmpty()) {
        QMessageBox::information(this, tr("Important notice"),
                                 tr("Please select an image first and then add it to library."));
        ui->pushButton_update->setEnabled(true);
        return;
    }

    ui->tabWidget->setCurrentIndex(1);

    // First encounter: run the full (slow, network-bound) extraction pipeline.
    // If the image is already in the library, just reload its stored annotations.
    if (!m_db.imgExists(m_currentImage)) {
        ui->statusbar->showMessage("Collecting and extracting info, please wait...", 2000);
        extractAndStore(m_currentImage);
    } else {
        ui->statusbar->showMessage("Image already added in library, fetching info...", 2000);
        ui->textEdit_daylight->setText(m_db.daylightOf(m_currentImage));
        ui->textEdit_weather->setText(m_db.weatherOf(m_currentImage));
        ui->textEdit_location->setText(m_db.locationOf(m_currentImage));
        ui->textEdit_person->setText(m_db.personTagsOf(m_currentImage));
        ui->textEdit_event->setText(m_db.eventOf(m_currentImage));
    }

    QPixmap pix(m_currentImage);
    ui->imgLabel_2->setPixmap(
        pix.transformed(orientationTransform(m_currentImage))
            .scaled(ui->imgLabel_2->width(), ui->imgLabel_2->height(), Qt::KeepAspectRatio));

    showImageMetadata(m_currentImage);
    showImageResults();
    refreshComboBoxes();

    ui->pushButton_update->setEnabled(true);
}

void MainWindow::on_pushButton_update_clicked()
{
    const QString daylight  = ui->textEdit_daylight->toPlainText();
    const QString weather   = ui->textEdit_weather->toPlainText();
    const QString location  = ui->textEdit_location->toPlainText();
    const QString personTag = ui->textEdit_person->toPlainText();
    const QString event     = ui->textEdit_event->toPlainText();

    // Bitwise & (not &&) is intentional: it does not short-circuit, so every
    // field is written even if an earlier update fails. The combined result is
    // true only when all five updates succeed.
    if (m_db.setPersonTags(personTag, m_currentImage)
        & m_db.setDaylight(daylight, m_currentImage)
        & m_db.setWeather(weather, m_currentImage)
        & m_db.setLocation(location, m_currentImage)
        & m_db.setEvent(event, m_currentImage)) {
        ui->statusbar->showMessage("Data updated!", 5000);
    } else {
        ui->statusbar->showMessage("Data update failed!", 5000);
    }

    refreshComboBoxes();
}

void MainWindow::extractAndStore(const QString &imagePath)
{
    services::ExifReader::Result result = m_exifReader.read(imagePath);
    domain::ImageRecord record = result.record; // path already set by the reader

    // The daylight/weather/location lookups are blocking network calls made on
    // the GUI thread, so this can stall the UI until they return.
    if (result.parsed) {
        record.daylightStatus = m_daylight.classify(record.latitude, record.longitude,
                                                     record.dateTimeOriginal);
        record.weatherStatus  = m_weather.describe(record.latitude, record.longitude,
                                                    record.dateTimeOriginal);
        record.location       = m_geocoding.reverseGeocode(record.latitude, record.longitude);
    }

    m_db.addImg(record);

    ui->textEdit_daylight->setText(record.daylightStatus);
    ui->textEdit_weather->setText(record.weatherStatus);
    ui->textEdit_location->setText(record.location);
    ui->textEdit_person->setText(record.personTags);
    ui->textEdit_event->setText(record.event);
}

void MainWindow::on_listView_2_activated(const QModelIndex &index)
{
    const QString imagePath = ui->listView_2->model()->data(index).toString();
    m_libraryImage = imagePath;

    const data::CaptureInfo info = m_db.captureInfo(imagePath);

    if (info.latitude != 0 || info.longitude != 0) {
        QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
        ui->mView_2->setAttribute(Qt::WA_DeleteOnClose); // delete on close/exit
        ui->mView_2->load(QUrl("https://www.google.com/maps/place/"
                               + QString::number(info.latitude) + ","
                               + QString::number(info.longitude)));
        ui->mView_2->setZoomFactor(0.85);
        ui->mView_2->setWindowTitle("Image Location on Map");
        ui->mView_2->show();

        // Shrink the image/table to make room for the map.
        ui->imgLabel_3->setFixedSize(400, ui->imgLabel_3->height());
        ui->imgLabel_3->move(420, ui->imgLabel_3->pos().y());
        ui->tableView_2->setFixedSize(800, 100);
    } else {
        // No coordinates: hide the map and use the full width.
        ui->mView_2->setVisible(0);
        ui->imgLabel_3->setFixedSize(750, ui->imgLabel_3->height());
        ui->imgLabel_3->move(430, ui->imgLabel_3->pos().y());
        ui->tableView_2->setFixedSize(1180, 100);
    }

    QPixmap pix(imagePath);
    ui->imgLabel_3->setPixmap(
        pix.transformed(orientationTransform(imagePath))
            .scaled(ui->imgLabel_3->width(), ui->imgLabel_3->height(), Qt::KeepAspectRatio));

    auto *model = new QSqlQueryModel(this);
    model->setQuery(m_db.allData(imagePath)); // Issue #15: executed once in the data layer
    ui->tableView_2->setModel(model);
    ui->tableView_2->horizontalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    ui->tableView_2->horizontalHeader()->setDefaultAlignment(Qt::AlignLeft);
}

void MainWindow::on_pushButton_remImage_clicked()
{
    if (!m_libraryImage.isNull()) {
        m_db.removeImg(m_libraryImage);
    }
    refreshComboBoxes();
    ui->statusbar->showMessage("Image successfully deleted from app!", 2000);
}

void MainWindow::on_comboBox_make_currentIndexChanged(const QString &)
{
    m_filterMake = ui->comboBox_make->currentText();
    refreshResults();
}

void MainWindow::on_comboBox_daylight_currentIndexChanged(const QString &)
{
    m_filterDaylight = ui->comboBox_daylight->currentText();
    refreshResults();
}

void MainWindow::on_comboBox_weather_currentIndexChanged(const QString &)
{
    m_filterWeather = ui->comboBox_weather->currentText();
    refreshResults();
}

void MainWindow::on_comboBox_location_currentIndexChanged(const QString &)
{
    m_filterLocation = ui->comboBox_location->currentText();
    refreshResults();
}

void MainWindow::on_comboBox_person_currentIndexChanged(const QString &)
{
    m_filterPerson = ui->comboBox_person->currentText();
    refreshResults();
}

void MainWindow::on_comboBox_event_currentIndexChanged(const QString &)
{
    m_filterEvent = ui->comboBox_event->currentText();
    refreshResults();
}

void MainWindow::on_pushButton_glogin_clicked()
{
    const QString userCode = m_calendar.requestDeviceCode();
    ui->statusbar->showMessage(userCode, 10000);
    ui->textEdit_device_code->setVisible(true);
    ui->textEdit_device_code->setText(userCode);

    // Open Google's device-authorization page in the embedded browser so the
    // user can enter the code shown above. Google rejects the default QtWebEngine
    // user agent on this page, so we spoof a desktop Firefox UA.
    QCoreApplication::setAttribute(Qt::AA_EnableHighDpiScaling);
    ui->mView_login->setAttribute(Qt::WA_DeleteOnClose);
    QWebEngineProfile::defaultProfile()->setHttpUserAgent(
        "Mozilla/5.0 (X11; Linux x86_64; rv:57.0) Gecko/20100101 Firefox/57.0");
    ui->mView_login->load(QUrl("https://www.google.com/device"));
    ui->mView_login->setZoomFactor(0.85);
    ui->mView_login->resize(ui->mView_login->width(), ui->mView_login->height());
    ui->mView_login->show();
}

void MainWindow::on_pushButton_get_event_clicked()
{
    ui->textEdit_device_code->setVisible(false);

    const data::CaptureInfo info = m_db.captureInfo(m_currentImage);

    QString date = info.dateTimeOriginal.left(10); // "2019:09:04"
    date.replace(":", "-");                          // "2019-09-04"

    // Acquire the access token before issuing the calendar query.
    m_calendar.fetchAccessToken();
    ui->textEdit_event->setText(m_calendar.eventOn(date));
}

void MainWindow::on_pushButton_get_person_clicked()
{
    QPixmap pix(m_currentImage);
    const std::vector<QString> names = m_faceRec.predictFaces(qPixmapToCvMat(pix));

    QStringList parts;
    for (const QString &name : names) {
        parts << name;
    }
    ui->textEdit_person->setText(parts.join(", "));
}

void MainWindow::on_pushButton_2_clicked()
{
    QApplication::setAttribute(Qt::AA_DisableWindowContextHelpButton);
    m_licenseDialog = new LicenseDialog(this);
    m_licenseDialog->show();
}

// --- private helpers -------------------------------------------------------

void MainWindow::showImageMetadata(const QString &imagePath)
{
    auto *model = new QSqlQueryModel(this);
    model->setQuery(m_db.allData(imagePath)); // Issue #15: no second exec in the UI
    ui->tableView->setModel(model);
}

void MainWindow::showImageResults()
{
    QSqlQuery query = m_db.pathsForAttributes(
        ui->comboBox_make->currentText(), ui->comboBox_daylight->currentText(),
        ui->comboBox_weather->currentText(), ui->comboBox_location->currentText(),
        ui->comboBox_person->currentText(), ui->comboBox_event->currentText());

    auto *model = new QSqlQueryModel(this);
    model->setQuery(query);
    ui->listView_2->setModel(model);
    ui->statusbar->showMessage("Total items = " + QString(model->rowCount()), 4000);
}

void MainWindow::refreshResults()
{
    QSqlQuery query = m_db.pathsForAttributes(m_filterMake, m_filterDaylight, m_filterWeather,
                                              m_filterLocation, m_filterPerson, m_filterEvent);
    auto *model = new QSqlQueryModel(this);
    model->setQuery(query);
    ui->listView_2->setModel(model);
    ui->statusbar->showMessage(QString(model->rowCount()), 4000);
}

void MainWindow::refreshComboBoxes()
{
    populateCombo(ui->comboBox_make, m_db.allMakes());
    populateCombo(ui->comboBox_daylight, m_db.allDaylights());
    populateCombo(ui->comboBox_weather, m_db.allWeathers());
    populateCombo(ui->comboBox_location, m_db.allLocations());
    populateCombo(ui->comboBox_person, m_db.allPersons());
    populateCombo(ui->comboBox_event, m_db.allEvents());
}

void MainWindow::populateCombo(QComboBox *box, QSqlQuery query)
{
    auto *model = new QSqlQueryModel(this);
    model->setQuery(query); // Issue #15: query is already executed in the data layer
    box->setModel(model);
}

QTransform MainWindow::orientationTransform(const QString &imagePath)
{
    QTransform transform;
    QSqlQuery query = m_db.orientation(imagePath); // Issue #15: executed once
    while (query.next()) {
        // Issue #24: only orientation 6 (sensor rotated 90 CW) is corrected;
        // every other value is shown as-is. Preserved unchanged.
        if (query.value(0).toInt() == 6) {
            transform.rotate(90);
        } else {
            transform.rotate(0);
        }
    }
    return transform;
}

} // namespace pa::ui
