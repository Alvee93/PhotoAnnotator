#pragma once

#include <QMainWindow>
#include <QModelIndex>
#include <QSqlQuery>
#include <QString>
#include <QTransform>

#include "data/DatabaseManager.h"
#include "services/CalendarService.h"
#include "services/DaylightService.h"
#include "services/ExifReader.h"
#include "services/GeocodingService.h"
#include "services/WeatherService.h"
#include "vision/FaceRecognizer.h"

class QComboBox;
class QFileSystemModel;

namespace Ui { class MainWindow; }

namespace pa::ui {

class LicenseDialog;

/**
 * @brief Application main window and thin presentation controller.
 *
 * Owns the directory/file browser models and orchestrates the annotation
 * pipeline by delegating to its collaborators: it reads EXIF via ExifReader,
 * enriches the record through the Daylight/Weather/Geocoding/Calendar services
 * and FaceRecognizer, persists everything through DatabaseManager, and drives
 * the library/browse views.
 *
 * The original MainWindow was a "god object" wired to file-scope globals (the
 * database handle, every service object and the current selection / filter
 * state all lived as globals in mainwindow.cpp). Those globals are now members
 * of this window -- the single owner of the session -- which is also the seam
 * through which the future face-enrollment feature and any unit tests would
 * inject their own collaborators.
 *
 * Slots named on_<object>_<signal>() are auto-connected to the widgets defined
 * in mainwindow.ui; their names are preserved so the .ui keeps working.
 */
class MainWindow : public QMainWindow {
    Q_OBJECT

public:
    explicit MainWindow(QWidget *parent = nullptr);
    ~MainWindow() override;

private slots:
    void on_treeView_clicked(const QModelIndex &index);
    void on_listView_clicked(const QModelIndex &index);
    void on_pushButton_clicked();
    void on_quickBrowse_clicked();
    void on_listView_2_activated(const QModelIndex &index);
    void on_pushButton_update_clicked();
    void on_pushButton_remImage_clicked();
    void on_comboBox_make_currentIndexChanged(const QString &value);
    void on_comboBox_daylight_currentIndexChanged(const QString &value);
    void on_comboBox_weather_currentIndexChanged(const QString &value);
    void on_comboBox_location_currentIndexChanged(const QString &value);
    void on_comboBox_person_currentIndexChanged(const QString &value);
    void on_comboBox_event_currentIndexChanged(const QString &value);
    void on_pushButton_glogin_clicked();
    void on_pushButton_get_event_clicked();
    void on_pushButton_get_person_clicked();
    void on_pushButton_2_clicked();

private:
    /// Read EXIF, derive annotations and persist one row for @p imagePath.
    void extractAndStore(const QString &imagePath);
    /// Repopulate every filter combo box from the database.
    void refreshComboBoxes();
    /// Show all metadata columns for @p imagePath in the Manage tab table.
    void showImageMetadata(const QString &imagePath);
    /// Populate the results list from the current combo-box selections.
    void showImageResults();
    /// Repopulate the results list from the stored filter state.
    void refreshResults();
    /// Bind a single-column query model to @p box.
    void populateCombo(QComboBox *box, QSqlQuery query);
    /// Build the preview rotation from the stored EXIF orientation.
    QTransform orientationTransform(const QString &imagePath);

    ::Ui::MainWindow *ui;

    QFileSystemModel *m_dirModel  = nullptr;
    QFileSystemModel *m_fileModel = nullptr;
    LicenseDialog    *m_licenseDialog = nullptr;

    // Session state (formerly file-scope globals in mainwindow.cpp).
    QString m_folderPath;   ///< directory shown in the file list view
    QString m_currentImage; ///< image selected in Browse (target of "Add to Library")
    QString m_libraryImage; ///< image selected in the results list (target of "Remove")

    // Last selected value of each library filter combo box.
    QString m_filterMake, m_filterDaylight, m_filterWeather;
    QString m_filterLocation, m_filterPerson, m_filterEvent;

    // Collaborators, owned by the window (were globals, reused per request).
    data::DatabaseManager      m_db;
    services::ExifReader       m_exifReader;
    services::DaylightService  m_daylight;
    services::WeatherService   m_weather;
    services::GeocodingService m_geocoding;
    services::CalendarService  m_calendar;
    vision::FaceRecognizer     m_faceRec;
};

} // namespace pa::ui
