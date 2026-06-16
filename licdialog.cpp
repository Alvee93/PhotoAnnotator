#include "licdialog.h"
#include "ui_licdialog.h"

/** @brief Construct the dialog and initialize the generated UI. */
LicDialog::LicDialog(QWidget *parent) :
    QDialog(parent),
    ui(new Ui::LicDialog)
{
    ui->setupUi(this);
}

/** @brief Destructor; releases the generated UI object. */
LicDialog::~LicDialog()
{
    delete ui;
}
