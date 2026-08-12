#pragma once

#include <QDialog>

namespace Ui { class LicenseDialog; }

namespace pa::ui {

/**
 * @brief Modeless "About / License" dialog showing the application's licence text.
 *
 * A pure Qt Designer dialog: all content lives in licensedialog.ui and there is
 * no custom behaviour beyond standard setup/teardown. (Was LicDialog.)
 */
class LicenseDialog : public QDialog {
    Q_OBJECT

public:
    explicit LicenseDialog(QWidget *parent = nullptr);
    ~LicenseDialog() override;

private:
    ::Ui::LicenseDialog *ui;
};

} // namespace pa::ui
