#pragma once

#include <QDialog>
#include <QMessageBox>

#include <libcourierx/models/account.h>
#include <libcourierx/clients/google-oauth-client.h>


class QLineEdit;
class QComboBox;
class QStackedWidget;
class QPushButton;
class QCheckBox;

QT_BEGIN_NAMESPACE

namespace Ui {
    class LoginDialog;
}

QT_END_NAMESPACE

class LoginDialog : public QDialog
{
    Q_OBJECT

public:
    explicit LoginDialog(QWidget *parent = nullptr);
    ~LoginDialog() override;

    Account account() const;

private slots:
    void onProviderChanged(int index) const;
    void onSignInClicked();
    void onCancelClicked();
    void onGoogleAuthorized(const QString &accessToken, const QString &refreshToken, const QString &emailAddress);
    void onGoogleAuthorizationFailed(const QString &reason);

private:
    Ui::LoginDialog *ui;
    GoogleOAuthClient m_googleOAuthClient;
    Account m_gmailAccount;
    bool m_gmailSignedIn = false;

};
