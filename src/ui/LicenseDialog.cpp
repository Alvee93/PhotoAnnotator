#include "ui/LicenseDialog.h"
#include "ui_licensedialog.h"

namespace pa::ui {

LicenseDialog::LicenseDialog(QWidget *parent)
    : QDialog(parent)
    , ui(new ::Ui::LicenseDialog)
{
    ui->setupUi(this);
}

LicenseDialog::~LicenseDialog()
{
    delete ui;
}

} // namespace pa::ui
