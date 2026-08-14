#pragma once

#include <QWidget>

QT_BEGIN_NAMESPACE
namespace Ui { class TitleBar; }
QT_END_NAMESPACE


class TitleBar : public QWidget
{
    Q_OBJECT
public:
    explicit TitleBar(QWidget *parent = nullptr, bool refreshEnabled = false, bool undoEnabled = false,
                      bool redoEnabled = false, bool searchEnabled = false, bool windowMaximized = false);
    ~TitleBar() override;

    void setRefreshEnabled(bool enable);
    void setUndoEnabled(bool enable);
    void setRedoEnabled(bool enable);
    void setSearchEnabled(bool enable);
    void clearSearch();
    void showAlert(const QString &text);
    void setWindowMaximized(bool maximized);

signals:
    void refreshRequested();
    void undoRequested();
    void redoRequested();
    void searchRequested(const QString &searchText);
    void searchCleared();
    void showAlertDialog();
    void showSettingsDialog();
    void minimizeRequested();
    void maximizeRequested();
    void closeRequested();

protected:
    void mousePressEvent(QMouseEvent *event) override;

private slots:
    void searchTextBox_TextChanged(const QString &searchText);

private:
    Ui::TitleBar *ui;
    bool m_refreshEnabled;
    bool m_undoEnabled;
    bool m_redoEnabled;
    bool m_searchEnabled;
    bool m_windowMaximized;

};
