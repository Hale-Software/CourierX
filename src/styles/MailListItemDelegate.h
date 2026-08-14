#pragma once

#include <QStyledItemDelegate>


class MailListItemDelegate : public QStyledItemDelegate
{
    Q_OBJECT
public:
    explicit MailListItemDelegate(QObject *parent = nullptr);

    void paint(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    QSize sizeHint(const QStyleOptionViewItem &option, const QModelIndex &index) const override;
    bool editorEvent(QEvent *event, QAbstractItemModel *model,
                      const QStyleOptionViewItem &option, const QModelIndex &index) override;

    QModelIndex hoveredIndex();

signals:
    void flagRequested(quint32 uid);
    void deleteRequested(quint32 uid);

public slots:
    void setHoveredIndex(const QModelIndex &index);

private:
    static QString extractDisplayName(const QString &fromHeader);
    void paintHeader(QPainter *painter, const QStyleOptionViewItem &option, const QModelIndex &index) const;

    QRect flagIconRect(const QStyleOptionViewItem &option) const;
    QRect deleteIconRect(const QStyleOptionViewItem &option) const;

    QPersistentModelIndex m_hoveredIndex;

};
