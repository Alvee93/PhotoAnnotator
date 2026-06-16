#ifndef MAINWINDOW_H
#define MAINWINDOW_H

#include <QMainWindow>
#include <QFileSystemModel>
#include <QFileDialog>
#include <exif.h>
#include <dbmanager.h>
#include <stdio.h>
#include <fstream>
#include<QtCore>
#include<QtGui>

#include <QSqlQueryModel>
#include <QSqlQuery>

#include <QSqlError>
#include <QSqlRecord>
#include <QDebug>

#include <QMessageBox>

#include <stdlib.h>
#include <daylightclass.h>
#include <weatherclass.h>
#include <gmapclass.h>
#include <gcalendar.h>

#include <QWebEngineView>
#include <QWebEngineProfile>

#include <vector>
#include <sstream>
#include "facerec.h"

#include <licdialog.h>

QT_BEGIN_NAMESPACE
namespace Ui { class MainWindow; }
QT_END_NAMESPACE

/**
 * @brief Application main window and central controller.
 *
 * Owns the directory/file browser models and orchestrates the annotation
 * pipeline: it reads EXIF metadata from a selected image, enriches it with
 * derived attributes (daylight phase, weather, location, calendar event,
 * recognised persons) via the helper classes, persists everything through
 * DbManager, and drives the library/browse views.
 *
 * The slots below whose names follow Qt's on_<object>_<signal>() convention
 * are auto-connected to the widgets defined in mainwindow.ui.
 */
class MainWindow : public QMainWindow
{
    Q_OBJECT

public:
    MainWindow(QWidget *parent = nullptr);
    ~MainWindow();

    /// Parse EXIF from the image at @p imgPath, derive the extra attributes
    /// and insert the resulting record into the database.
    void extract_exif(QString imgPath);

    /// Parse the comma-separated "datetime,latitude,longitude" string produced
    /// by DbManager::getDatetimeLatLongData() into the DateTime/Glat/Glong globals.
    void extractDatetimeLatLongData(string s);

private slots:
    void on_treeView_clicked(const QModelIndex &index);

    void on_listView_clicked(const QModelIndex &index);

    void on_pushButton_clicked();

    void on_quickBrowse_clicked();

    void show_image_metadata();
    void show_image_result();
    void show_allComboBoxes();

    void on_listView_2_activated(const QModelIndex &index);

    void on_pushButton_update_clicked();

    void on_pushButton_remImage_clicked();

    void updateListViewResult();
    void on_comboBox_make_currentIndexChanged(const QString &arg1);
    void on_comboBox_daylight_currentIndexChanged(const QString &arg1);

    void on_comboBox_weather_currentIndexChanged(const QString &arg1);

    void on_comboBox_location_currentIndexChanged(const QString &arg1);

    void on_comboBox_person_currentIndexChanged(const QString &arg1);

    void on_comboBox_event_currentIndexChanged(const QString &arg1);

    void on_pushButton_glogin_clicked();

    void on_pushButton_get_event_clicked();

    void on_pushButton_get_person_clicked();

    void on_pushButton_2_clicked();

private:
    Ui::MainWindow *ui;
    QFileSystemModel *dirModel;
    QFileSystemModel *fileModel;
    LicDialog *lic_obj;
};
#endif // MAINWINDOW_H
