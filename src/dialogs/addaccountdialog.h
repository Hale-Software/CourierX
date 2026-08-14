#pragma once

#include <QDialog>

#include <libcourierx/models/account.h>
#include <libcourierx/models/mail-provider.h>
#include <libcourierx/clients/google-oauth-client.h>


QT_BEGIN_NAMESPACE
namespace Ui { class AddAccountDialog; }
QT_END_NAMESPACE

class AddAccountDialog : public QDialog
{
    Q_OBJECT
public:
    explicit AddAccountDialog(QWidget *parent = nullptr);
    ~AddAccountDialog() override;

    Account account();

signals:
    void windowClosing();
    void accountAdded(const Account &account);
    void errorOccurred(const QString &message);

private slots:
    void emailTextBox_TextChanged(const QString &text);
    void setupAccountManually_Checked(bool checked);
    void connectButton_Clicked();

    // Manual Setup Page
    void manualSetupGoogleButton_Clicked();
    void manualSetupiCloudButton_Clicked();
    void manualSetupPOPButton_Clicked();
    void manualSetupIMAPButton_Clicked();
    void manualSetupPageBackButton_Clicked();

    // Finish Page
    void finishPageDoneButton_Clicked();
    void finishPageSetupAccountManually_Checked(bool checked);
    void finishPageEmailAddressTextBox_TextChanged(const QString &text);
    void finishPageNextButton_Clicked();

    void performSignIn(MailProvider provider);
    void onGoogleAuthorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress);
    void onGoogleAuthorizationFailed(const QString &reason);

private:
    bool isEmailAddressValid(const QString &emailAddress);
    MailProvider getMailProvider(const QString &emailAddress);

    Ui::AddAccountDialog *ui;
    GoogleOAuthClient m_googleOAuthClient;
    Account m_gmailAccount;
    bool m_gmailSignedIn = false;
    bool m_manualSetup = false;
    QString m_emailAddress;
    QString m_displayName;
    QString m_appSpecificPassword;
    bool m_syncCalendar = false;
    bool m_syncContacts = false;

};
