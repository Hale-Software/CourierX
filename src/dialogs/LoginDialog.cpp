#include "LoginDialog.h"
#include "ui_LoginDialog.h"

#include <QLineEdit>
#include <QComboBox>
#include <QStackedWidget>
#include <QPushButton>
#include <QCheckBox>
#include <QWidget>


LoginDialog::LoginDialog(QWidget *parent) : QDialog(parent), ui(new Ui::LoginDialog)
{
    ui->setupUi(this);
    setModal(true);

    connect(ui->accountProvider, &QComboBox::currentIndexChanged, this, &LoginDialog::onProviderChanged);
    connect(ui->loginButton, &QPushButton::clicked, this, &LoginDialog::onSignInClicked);
    connect(ui->cancelButton, &QPushButton::clicked, this, &LoginDialog::onCancelClicked);
    connect(&m_googleOAuthClient, &GoogleOAuthClient::authorized, this, &LoginDialog::onGoogleAuthorized);
    connect(&m_googleOAuthClient, &GoogleOAuthClient::authorizationFailed, this, &LoginDialog::onGoogleAuthorizationFailed);
}

LoginDialog::~LoginDialog()
{
    delete ui;
}

Account LoginDialog::account() const
{
    if (ui->accountProvider->currentIndex() == 0) {
        return m_gmailAccount;
    }

    Account acc = Account::makeICloud();
    acc.displayName = ui->icloudName->text();
    acc.emailAddress = ui->icloudEmail->text();
    acc.appSpecificPassword = ui->icloudAppSpecificPassword->text();
    acc.syncCalendar = ui->icloudSyncCalendar->isChecked();
    acc.syncContacts = ui->icloudSyncContacts->isChecked();
    return acc;
}

void LoginDialog::onProviderChanged(const int index) const
{
    ui->stackedWidget->setCurrentIndex(index);
}

void LoginDialog::onSignInClicked()
{
    if (ui->accountProvider->currentIndex() == 0) {
        m_gmailSignedIn = false;
        m_googleOAuthClient.authorize(ui->googleSyncCalendar->isChecked(), ui->googleSyncContacts->isChecked());
    } else {
        this->accept();
    }
}

void LoginDialog::onCancelClicked()
{
    this->reject();
}

void LoginDialog::onGoogleAuthorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress)
{
    m_gmailAccount = Account::makeGmail();
    m_gmailAccount.emailAddress = emailAddress;
    m_gmailAccount.displayName = emailAddress;
    m_gmailAccount.oauthAccessToken = accessToken;
    m_gmailAccount.oauthRefreshToken = refreshToken;
    m_gmailAccount.syncCalendar = ui->googleSyncCalendar->isChecked();
    m_gmailAccount.syncContacts = ui->googleSyncContacts->isChecked();

    m_gmailSignedIn = true;
    this->accept();
}

void LoginDialog::onGoogleAuthorizationFailed(const QString &reason)
{
    m_gmailSignedIn = false;
    QMessageBox::critical(this, tr("Error Signing In"), reason);
}
