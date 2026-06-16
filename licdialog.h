#ifndef LICDIALOG_H
#define LICDIALOG_H

#include <QDialog>

namespace Ui {
class LicDialog;
}

/**
 * @brief Modeless "About/License" dialog showing the application's licence text.
 *
 * Pure Qt Designer dialog: all content lives in licdialog.ui and there is no
 * custom behaviour beyond standard setup/teardown.
 */
class LicDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LicDialog(QWidget *parent = nullptr);
    ~LicDialog();

private:
    Ui::LicDialog *ui;
};

#endif // LICDIALOG_H
