#include <QScreen>
#include <QGuiApplication>
#include <QStackedWidget>
#include <QLabel>
#include <QPushButton>
#include <QCheckBox>
#include <QLineEdit>
#include <QToolButton>
#include <QMessageBox>
#include <QString>
#include <QStringList>
#include <QRegularExpression>
#include <QRegularExpressionMatch>

#include "AddAccountDialog.h"
#include "ui_AddAccountDialog.h"


AddAccountDialog::AddAccountDialog(QWidget *parent) : QDialog(parent), ui(new Ui::AddAccountDialog)
{
    ui->setupUi(this);
    ui->stackedWidget->setCurrentIndex(0);

    connect(ui->emailTextBox, &QLineEdit::textChanged, this, &AddAccountDialog::emailTextBox_TextChanged);
    connect(ui->connectButton, &QPushButton::clicked, this, &AddAccountDialog::connectButton_Clicked);
    connect(ui->setupAccountManually, &QCheckBox::stateChanged, this, &AddAccountDialog::setupAccountManually_Checked);
    connect(ui->finishPageDoneButton, &QPushButton::clicked, this, &AddAccountDialog::finishPageDoneButton_Clicked);
    connect(ui->finishPageSetupAccountManually, &QCheckBox::stateChanged, this, &AddAccountDialog::finishPageSetupAccountManually_Checked);
    connect(ui->finishPageEmailAddressTextBox, &QLineEdit::textChanged, this, &AddAccountDialog::finishPageEmailAddressTextBox_TextChanged);
    connect(ui->finishPageNextButton, &QPushButton::clicked, this, &AddAccountDialog::finishPageNextButton_Clicked);
    connect(ui->manualSetupGoogleButton, &QPushButton::clicked, this, &AddAccountDialog::manualSetupGoogleButton_Clicked);
    connect(ui->manualSetupiCloudButton, &QPushButton::clicked, this, &AddAccountDialog::manualSetupiCloudButton_Clicked);
    connect(ui->manualSetupPOPButton, &QPushButton::clicked, this, &AddAccountDialog::manualSetupPOPButton_Clicked);
    connect(ui->manualSetupIMAPButton, &QPushButton::clicked, this, &AddAccountDialog::manualSetupIMAPButton_Clicked);
    connect(ui->manualSetupPageBackButton, &QPushButton::clicked, this, &AddAccountDialog::manualSetupPageBackButton_Clicked);

    connect(&m_googleOAuthClient, &GoogleOAuthClient::authorized, this, &AddAccountDialog::onGoogleAuthorized);
    connect(&m_googleOAuthClient, &GoogleOAuthClient::authorizationFailed, this, &AddAccountDialog::onGoogleAuthorizationFailed);

    const QRect screenGeometry = QGuiApplication::primaryScreen()->geometry();
    move(screenGeometry.center() - rect().center());
}

AddAccountDialog::~AddAccountDialog()
{
    delete ui;
}

Account AddAccountDialog::account()
{
    if (getMailProvider(ui->emailTextBox->text()) == MailProvider::Gmail && m_gmailSignedIn)
        return m_gmailAccount;

    if (getMailProvider(ui->emailTextBox->text()) == MailProvider::iCloud) {
        Account acc = Account::makeICloud();
        acc.displayName = m_displayName;
        acc.emailAddress = m_emailAddress;
        acc.appSpecificPassword = m_appSpecificPassword;
        acc.syncCalendar = m_syncCalendar;
        acc.syncContacts = m_syncContacts;
        return acc;
    }

    return Account();
}

void AddAccountDialog::emailTextBox_TextChanged(const QString &text)
{
    if (isEmailAddressValid(text)) {
        ui->connectButton->setEnabled(true);
    } else {
        ui->connectButton->setEnabled(false);
    }
}

void AddAccountDialog::setupAccountManually_Checked(bool checked)
{
    m_manualSetup = checked;
}

void AddAccountDialog::connectButton_Clicked()
{
    m_emailAddress = ui->emailTextBox->text();
    if (!m_manualSetup) {
        performSignIn(getMailProvider(ui->emailTextBox->text()));
    } else {
        ui->stackedWidget->setCurrentIndex(1);
    }
}

void AddAccountDialog::manualSetupGoogleButton_Clicked()
{
    performSignIn(MailProvider::Gmail);
}

void AddAccountDialog::manualSetupiCloudButton_Clicked()
{
    performSignIn(MailProvider::iCloud);
}

void AddAccountDialog::manualSetupPOPButton_Clicked()
{

}

void AddAccountDialog::manualSetupIMAPButton_Clicked()
{

}

void AddAccountDialog::manualSetupPageBackButton_Clicked()
{
    ui->stackedWidget->setCurrentIndex(0);
}

void AddAccountDialog::finishPageDoneButton_Clicked()
{
    this->accept();
}

void AddAccountDialog::finishPageSetupAccountManually_Checked(bool checked)
{
    m_manualSetup = checked;
}

void AddAccountDialog::finishPageEmailAddressTextBox_TextChanged(const QString &text)
{
    if (isEmailAddressValid(text)) {
        ui->finishPageNextButton->setEnabled(true);
    } else {
        ui->finishPageNextButton->setEnabled(false);
    }
}

void AddAccountDialog::finishPageNextButton_Clicked()
{
    if (!m_manualSetup) {
        performSignIn(getMailProvider(ui->emailTextBox->text()));
    } else {
        m_emailAddress = ui->emailTextBox->text();
        ui->stackedWidget->setCurrentIndex(1);
    }
}

void AddAccountDialog::performSignIn(MailProvider provider)
{
    ui->stackedWidget->setCurrentIndex(5);
    ui->addingAccountLabel->setText(tr("Signing in to %1...").arg(m_emailAddress));

    switch (provider) {
        case MailProvider::Gmail:
            m_gmailSignedIn = false;
            m_googleOAuthClient.authorize(m_syncCalendar, m_syncContacts);
            break;
        case MailProvider::iCloud:
            this->accept();
            break;
        default:
            QMessageBox::critical(this, tr("Error Signing In"), tr("Unsupported mail provider"));
            break;
    }
}

void AddAccountDialog::onGoogleAuthorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress)
{
    m_gmailAccount = Account::makeGmail();
    m_gmailAccount.emailAddress = emailAddress;
    m_gmailAccount.displayName = emailAddress;
    m_gmailAccount.oauthAccessToken = accessToken;
    m_gmailAccount.oauthRefreshToken = refreshToken;
    m_gmailAccount.syncCalendar = m_syncCalendar;
    m_gmailAccount.syncContacts = m_syncContacts;
    m_gmailSignedIn = true;

    emit accountAdded(m_gmailAccount);
    ui->stackedWidget->setCurrentIndex(6);
    ui->accountAddResultLabel->setText("Account successfully added!");
}

void AddAccountDialog::onGoogleAuthorizationFailed(const QString &reason)
{
    m_gmailSignedIn = false;
    emit errorOccurred(reason);
    ui->stackedWidget->setCurrentIndex(6);
    ui->accountAddResultLabel->setText("Failed to add account");
    ui->finishPageErrorMessageLabel->setText(reason);
}

bool AddAccountDialog::isEmailAddressValid(const QString &emailAddress)
{
    // Standard, practical email regex pattern
    static const QRegularExpression regex(
        R"(^[a-zA-Z0-9._%+-]+@[a-zA-Z0-9.-]+\.[a-zA-Z]{2,}$)"
    );

    QRegularExpressionMatch match = regex.match(emailAddress);
    return match.hasMatch();
}

MailProvider AddAccountDialog::getMailProvider(const QString &emailAddress)
{
    if (!isEmailAddressValid(emailAddress))
        return MailProvider::Invalid;

    int atIndex = emailAddress.indexOf('@');
    QString domain = emailAddress.mid(atIndex + 1).toLower().trimmed();

    QStringList gmailDomains = {"gmail.com", "googlemail.com"};
    QStringList icloudDomains = {"icloud.com", "me.com", "mac.com"};

    if (gmailDomains.contains(domain))
        return MailProvider::Gmail;

    if (icloudDomains.contains(domain))
        return MailProvider::iCloud;

    return MailProvider::Other;
}
